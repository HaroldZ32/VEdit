#include "../app_shell.h"
#include "../command_registry.h"
#include "../../common/runtime_init.h"
#include "plugin_endpoint.h"
#include "plugin_host.h"

#include <QAction>
#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QTest>

#include <cstdio>

namespace {
using namespace vedit::app;

bool check(bool okay, const char *name)
{
    std::printf("%s %s\n", okay ? "PASS" : "FAIL", name);
    return okay;
}

bool waitFor(const std::function<bool()> &predicate, int timeout = 2000)
{
    QElapsedTimer timer;
    timer.start();
    while (!predicate() && timer.elapsed() < timeout) {
        QTest::qWait(10);
    }
    return predicate();
}

bool putFile(const QString &path, const QByteArray &bytes)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
}

QString installFixture(const QString &base, const QString &id, const QString &source,
                       const QString &dependency = {}, const QJsonValue &contributions = QJsonValue::Null)
{
    const auto root = base + '/' + id;
    if (!QDir().mkpath(root)) {
        return {};
    }
    QJsonArray dependencies;
    if (!dependency.isEmpty()) {
        dependencies.append(QJsonObject{{"id", dependency}, {"version", "1.0.0"}});
    }
    QJsonObject manifest{{"schema", 2}, {"id", id}, {"name", id}, {"version", "1.0.0"},
                         {"target", "linux-x86_64"}, {"runtime", "vedit-linux-x86_64-v1"},
                         {"dependencies", dependencies}};
    if (source.isEmpty()) {
        if (contributions.isNull()) {
            manifest.insert("contributions", QJsonObject{{"fixture", QJsonObject{{"profile", "profile.json"}}}});
            if (!putFile(root + "/profile.json", "{}\n")) {
                return {};
            }
        } else if (!contributions.isUndefined()) {
            manifest.insert("contributions", contributions);
        }
    } else {
        manifest.insert("entrypoint", "fixture");
        if (!QFile::copy(source, root + "/fixture")) {
            return {};
        }
    }
    return putFile(root + "/plugin.json", QJsonDocument(manifest).toJson()) ? root : QString{};
}

bool exerciseLimit(const QString &base, const QString &id, const QString &fixture, const QString &expected)
{
    vedit::plugins::PluginManifest manifest;
    manifest.root = installFixture(base, id, fixture);
    manifest.id = id;
    manifest.entrypoint = QStringLiteral("fixture");
    QString failure;
    auto finished = false;
    auto activated = false;
    PluginEndpoint endpoint(manifest, {
        [id](const QString &, const QJsonObject &, vedit::plugins::PluginServices::Reply reply,
             vedit::plugins::PluginServices::Reject) {
            if (id == QStringLiteral("backpressure")) {
                reply(QJsonObject{{"projectRoot", "/" + QString(512 * 1024, QLatin1Char('a'))},
                                  {"activePath", QJsonValue::Null}});
            }
        },
        [&] { activated = true; },
        [&](const QString &reason) { failure = reason; },
        [&] { finished = true; }
    }, nullptr);
    endpoint.start();
    const bool passed = waitFor([&] { return finished; }) && failure.contains(expected) && !activated;
    if (!passed) {
        std::fprintf(stderr, "fixture %s observed: %s\n", qPrintable(id), qPrintable(failure));
    }
    return passed;
}

bool reentrantClosure(const QString &base, const QString &fixture)
{
    vedit::plugins::PluginManifest manifest;
    manifest.id = QStringLiteral("reentrant");
    manifest.root = installFixture(base, manifest.id, fixture);
    manifest.entrypoint = QStringLiteral("fixture");
    bool activeDispatch = false;
    bool closedInDispatch = false;
    bool finishedInDispatch = false;
    bool finishing = false;
    bool dispatched = false;
    QEventLoop nested;
    PluginEndpoint endpoint(manifest, {
        [&](const QString &, const QJsonObject &, vedit::plugins::PluginServices::Reply reply,
            vedit::plugins::PluginServices::Reject) {
            activeDispatch = true;
            dispatched = putFile(manifest.root + "/dispatching", "ok");
            QTimer::singleShot(1500, &nested, &QEventLoop::quit);
            nested.exec();
            reply(QJsonObject{{"projectRoot", QJsonValue::Null}, {"activePath", QJsonValue::Null}});
            activeDispatch = false;
        },
        [] {},
        [&](const QString &) { closedInDispatch = activeDispatch; },
        [&] {
            finishedInDispatch = activeDispatch;
            finishing = true;
        }
    }, nullptr);
    endpoint.start();
    return waitFor([&] { return finishing; }) && dispatched && closedInDispatch && !finishedInDispatch;
}

bool childStopped(const QByteArray &pid)
{
    if (pid.toInt() <= 1) {
        return false;
    }
    QFile stat(QStringLiteral("/proc/") + QString::fromLatin1(pid) + "/stat");
    if (!stat.open(QIODevice::ReadOnly)) {
        return !stat.exists();
    }
    const auto record = stat.readAll();
    return record.mid(record.lastIndexOf(')') + 2, 1) == "Z";
}

bool hostGraph(const QString &base, const QString &fixture)
{
    for (const auto &id : {"valid", "timeout", "reject", "crash", "eof", "group"}) {
        if (installFixture(base, QLatin1String(id), fixture).isEmpty()) {
            return false;
        }
    }
    if (installFixture(base, "profile", {}, "valid").isEmpty() ||
        installFixture(base, "blocked", fixture, "reject").isEmpty()) {
        return false;
    }
    const QMap<QString, QJsonValue> emptyPackages{{"omitted", QJsonValue::Undefined},
        {"empty", QJsonObject{}}, {"nested", QJsonObject{{"one", QJsonObject{{"two", QJsonObject{}}}}}}};
    for (auto entry = emptyPackages.cbegin(); entry != emptyPackages.cend(); ++entry) {
        if (installFixture(base, entry.key(), {}, {}, entry.value()).isEmpty() ||
            installFixture(base, "requires-" + entry.key(), fixture, entry.key()).isEmpty()) {
            return false;
        }
    }
    qputenv("VEDIT_PLUGIN_PATH", QFile::encodeName(base));
    qputenv("VEDIT_HOST_XDG_DATA_HOME", QFile::encodeName(base + "/empty-xdg"));
    ShellOptions options;
    options.stateDir = base + "/state";
    options.restoreSession = false;
    options.showDefaultPanels = false;
    ApplicationShell shell(options);
    PluginHost host(shell);
    QElapsedTimer clock;
    clock.start();
    host.discover();
    bool passed = check(clock.elapsed() < 1000, "host discovery returns before initialization deadline");
    const auto command = [&](const QString &id) { return shell.commands()->action("plugin." + id + ".probe"); };
    passed &= check(waitFor([&] { return command("valid") && command("crash") && command("eof") && command("group"); }),
                    "real endpoints activate concurrently through registered commands");
    passed &= check(!command("timeout") && !command("reject") && !command("blocked"),
                    "unaccepted registrations and failed dependency are not published");
    if (auto *action = command("crash")) {
        action->trigger();
        passed &= check(waitFor([&] { return !command("crash"); }), "crashed endpoint command revoked");
    }
    if (auto *action = command("eof")) {
        action->trigger();
        passed &= check(waitFor([&] { return !command("eof"); }), "stdout EOF revokes a live endpoint");
    }
    passed &= check(waitFor([&] { return QFile::exists(base + "/valid/profiles"); }, 6500),
                    "fragmented RPC, error replies and initial resource graph processed");
    passed &= check(QFile::exists(base + "/timeout/registered") && QFile::exists(base + "/reject/registered") &&
                    !QFile::exists(base + "/blocked/started") && !command("timeout") && !command("reject"),
                    "timed-out and rejected registration rollback and dependency suppression");
    passed &= check(!QFile::exists(base + "/requires-omitted/started") &&
                    !QFile::exists(base + "/requires-empty/started") &&
                    !QFile::exists(base + "/requires-nested/started"),
                    "startup rejects empty resource packages and skips their dependants");
    QFile child(base + "/group/child");
    const auto pid = child.open(QIODevice::ReadOnly) ? child.readAll() : QByteArray{};
    passed &= check(!pid.isEmpty() && !childStopped(pid), "endpoint spawns a live group descendant");
    bool done = false;
    host.shutdown([&] { done = true; });
    passed &= check(waitFor([&] { return done; }) && QFile::exists(base + "/valid/shutdown") &&
                    QFile::exists(base + "/group/shutdown") && !command("valid"),
                    "graceful shutdown received and command revoked");
    passed &= check(waitFor([&] { return childStopped(pid); }), "forced shutdown reclaims a SIGTERM-resistant descendant");
    return passed;
}

} // namespace

int main(int argc, char **argv)
{
    vedit_runtime_init();
    QApplication app(argc, argv);
    if (argc != 2) {
        return 2;
    }
    qunsetenv("VEDIT_PLUGIN_EXEC");
    QTemporaryDir temp;
    if (!temp.isValid()) {
        return 2;
    }
    const QString fixture = QString::fromLocal8Bit(argv[1]);
    bool passed = hostGraph(temp.filePath("graph"), fixture);
    passed &= check(reentrantClosure(temp.path(), fixture), "endpoint retirement waits for nested service dispatch");
    passed &= check(exerciseLimit(temp.path(), "oversize", fixture, "stdout frame exceeded"), "stdout frame bound");
    passed &= check(exerciseLimit(temp.path(), "duplicate", fixture, "duplicate in-flight"), "duplicate in-flight ID bound");
    passed &= check(exerciseLimit(temp.path(), "backpressure", fixture, "outgoing frame or queue exceeded"), "outgoing backpressure bound");
    return passed ? 0 : 1;
}
