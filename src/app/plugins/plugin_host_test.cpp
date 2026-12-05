#include "app_shell.h"
#include "command_registry.h"
#include "editor_area.h"
#include "kernel/ktexteditor_provider.h"
#include "panel_registry.h"
#include "plugin_host.h"
#include "runtime_init.h"
#include "terminal_panel.h"
#include "terminal_widget.h"

#include <QAction>
#include <QApplication>
#include <QDir>
#include <QDockWidget>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QMenu>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTest>

#include <cstdio>

namespace {
using namespace vedit::app;

int failures = 0;

void check(const char *name, bool ok)
{
    std::printf("PLUGIN-TEST %s %s\n", ok ? "PASS" : "FAIL", name);
    failures += !ok;
}

bool put(const QString &path, const QByteArray &data)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
}

QString provider(const QString &path, const QString &id, const QString &library, int abi = 1,
                 bool symlink = false)
{
    const QString root = path + '/' + id;
    const QString relative = QStringLiteral("provider.so");
    const QJsonObject manifest{{"id", id}, {"name", id}, {"abi", abi}, {"library", relative}};
    check("fixture installed", QDir().mkpath(root) &&
        (symlink ? QFile::link(library, root + '/' + relative) : QFile::copy(library, root + '/' + relative)) &&
        put(root + QStringLiteral("/plugin.json"), QJsonDocument(manifest).toJson()));
    return root;
}

bool versionedManifest(const QString &root, const QString &id, const QString &dependency,
                       bool native, const QString &runtime = QStringLiteral("vedit-linux-x86_64-v1"),
                       QJsonObject contributions = {})
{
    QJsonArray dependencies;
    if (!dependency.isEmpty()) {
        dependencies.append(QJsonObject{{"id", dependency}, {"version", "1.0.0"}});
    }
    QJsonObject manifest{{"id", id}, {"name", id}, {"abi", 1}, {"schema", 2},
                         {"version", "1.0.0"}, {"target", "linux-x86_64"},
                         {"runtime", runtime}, {"dependencies", dependencies}};
    if (native) {
        manifest.insert("library", "provider.so");
    } else {
        if (!QDir().mkpath(root)) {
            return false;
        }
        if (contributions.isEmpty()) {
            contributions = QJsonObject{{"scala", QJsonObject{{"profile", "profile.json"}}}};
            if (!put(root + QStringLiteral("/profile.json"), "{}")) {
                return false;
            }
        }
        manifest.insert("contributions", contributions);
    }
    return put(root + QStringLiteral("/plugin.json"), QJsonDocument(manifest).toJson());
}

QString text(QPlainTextEdit *widget)
{
    return widget ? widget->toPlainText() : QString();
}

bool terminalContains(ApplicationShell &shell, const std::string &wanted)
{
    auto *dock = shell.panels()->dock(QStringLiteral("terminal"));
    auto *panel = dock ? qobject_cast<vedit::terminal::TerminalPanel *>(dock->widget()) : nullptr;
    if (!panel || !panel->terminal()) {
        return false;
    }
    const auto &screen = panel->terminal()->screen();
    // The terminal prompt can make an output marker wrap across physical rows.
    std::string rendered;
    for (int row = 0; row < screen.bufferLines(); ++row) {
        rendered += screen.bufferLineText(row);
    }
    return rendered.find(wanted) != std::string::npos;
}

void checkWait(const char *name, const std::function<bool()> &condition)
{
    for (int i = 0; i < 150 && !condition(); ++i) {
        QTest::qWait(20);
    }
    check(name, condition());
}

qint64 readPid(const QString &path)
{
    QFile marker(path);
    return marker.open(QIODevice::ReadOnly) ? marker.readAll().trimmed().toLongLong() : 0;
}

bool childIsLive(qint64 pid)
{
    if (pid <= 0) {
        return false;
    }
    QFile stat(QStringLiteral("/proc/%1/stat").arg(pid));
    if (!stat.open(QIODevice::ReadOnly)) {
        return false;
    }
    const QByteArray row = stat.readAll();
    const auto state = row.lastIndexOf(") ") + 2;
    return state >= 2 && state < row.size() && row.at(state) != 'Z' && row.at(state) != 'X';
}

QAction *command(ApplicationShell &shell, const char *id)
{
    return shell.commands()->action(QStringLiteral("plugin.") + QString::fromLatin1(id));
}

void trigger(ApplicationShell &shell, const char *id)
{
    if (auto *action = command(shell, id)) {
        action->trigger();
    }
    QApplication::processEvents();
}

} // namespace

int main(int argc, char **argv)
{
    vedit_runtime_init();
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("VEdit Plugin Host Test"));
    QTemporaryDir scratch;
    if (!scratch.isValid() || argc != 4) {
        return 2;
    }
    qputenv("XDG_DATA_HOME", (scratch.path() + QStringLiteral("/data")).toUtf8());
    qunsetenv("VEDIT_HOST_XDG_DATA_HOME");
    qunsetenv("VEDIT_PLUGIN_PATH");

    ShellOptions options;
    options.stateDir = scratch.filePath(QStringLiteral("state"));
    options.showDefaultPanels = false;
    options.restoreSession = false;
    options.deferSessionRestore = true;
    ApplicationShell shell(options);
    shell.setEditorProvider(vedit::editor::makeEditCoreProvider());
    shell.panels()->setFactory(QStringLiteral("terminal"), vedit::terminal::terminalPanelFactory());
    {
        PluginHost empty(shell);
        empty.discover();
        check("absent plugins leave the registry empty", command(shell, "alpha.show") == nullptr);
    }

    const QString badAbiRoot = scratch.filePath(QStringLiteral("bad-abi"));
    const QString wrong = provider(badAbiRoot, QStringLiteral("wrong"), QString::fromLocal8Bit(argv[3]));
    const QString manifestAbi = provider(badAbiRoot, QStringLiteral("alpha"), QString::fromLocal8Bit(argv[1]), 2);
    const QString badStartRoot = scratch.filePath(QStringLiteral("bad-start"));
    const QString badStart = provider(badStartRoot, QStringLiteral("alpha"), QString::fromLocal8Bit(argv[1]));
    check("rollback marker requested", put(badStart + QStringLiteral("/reject"), {}));
    const QString escapeRoot = scratch.filePath(QStringLiteral("escape"));
    const QString escape = provider(escapeRoot, QStringLiteral("alpha"), QString::fromLocal8Bit(argv[1]), 1, true);
    const QString firstRoot = scratch.filePath(QStringLiteral("first"));
    const QString first = provider(firstRoot, QStringLiteral("alpha"), QString::fromLocal8Bit(argv[1]));
    const QString secondRoot = scratch.filePath(QStringLiteral("second"));
    const QString second = provider(secondRoot, QStringLiteral("alpha"), QString::fromLocal8Bit(argv[1]));
    const QString beta = provider(scratch.filePath(QStringLiteral("data/vedit/plugins")),
                                  QStringLiteral("beta"), QString::fromLocal8Bit(argv[2]));
    qputenv("VEDIT_PLUGIN_PATH", QStringList{badAbiRoot, badStartRoot, escapeRoot, firstRoot, secondRoot}.join(':').toUtf8());

    QPointer<QDockWidget> pluginDock;
    QPointer<QAction> pluginAction;
    qint64 shutdownChild = 0;
    {
        PluginHost host(shell);
        host.discover();
        check("manifest ABI refused before start", !QFile::exists(manifestAbi + QStringLiteral("/started")));
        check("descriptor ABI refused before start", !QFile::exists(wrong + QStringLiteral("/started")));
        check("escaping library refused", !QFile::exists(escape + QStringLiteral("/started")));
        check("rejected start stopped and rolled back", QFile::exists(badStart + QStringLiteral("/stopped")) &&
            shell.panels()->dock(QStringLiteral("plugin.alpha.status")) == nullptr &&
            shell.panels()->dock(QStringLiteral("terminal")) == nullptr);
        check("first successful provider and independent default root loaded",
            QFile::exists(first + QStringLiteral("/started")) && QFile::exists(beta + QStringLiteral("/started")) &&
            !QFile::exists(second + QStringLiteral("/started")));
        shell.startSession();
        host.sendInitialContext();
        shell.resize(1024, 680);
        shell.show();
        QApplication::processEvents();

        const auto *menu = shell.findChild<QMenu *>(QStringLiteral("menu-project"));
        pluginAction = command(shell, "alpha.show");
        check("command registered in Project menu", menu && pluginAction && menu->actions().contains(pluginAction));
        trigger(shell, "alpha.show");
        pluginDock = shell.panels()->dock(QStringLiteral("plugin.alpha.status"));
        auto *alphaText = shell.findChild<QPlainTextEdit *>(QStringLiteral("plugin.alpha.status.activity"));
        check("command shows real read-only text dock", pluginDock && pluginDock->isVisible() && alphaText &&
            alphaText->isReadOnly() && text(alphaText) == QStringLiteral("alpha command"));
        if (pluginDock) {
            pluginDock->close();
        }
        if (auto *view = shell.commands()->action(QStringLiteral("view.panel.plugin.alpha.status"))) {
            view->trigger();
        }
        check("View menu reopens plugin dock", pluginDock && pluginDock->isVisible());
        if (auto *button = shell.findChild<QPushButton *>(QStringLiteral("plugin.alpha.status.ack"))) {
            QTest::mouseClick(button, Qt::LeftButton);
        }
        QApplication::processEvents();
        check("button emits panel-scoped event", text(alphaText) == QStringLiteral("Acknowledged"));
        if (auto *input = shell.findChild<QLineEdit *>(QStringLiteral("plugin.alpha.status.note"))) {
            input->setText(QStringLiteral("你好 VEdit"));
            QTest::keyClick(input, Qt::Key_Return);
        }
        QApplication::processEvents();
        check("input submits copied UTF-8", text(alphaText) == QStringLiteral("Note 你好 VEdit"));

        trigger(shell, "beta.show");
        auto *betaText = shell.findChild<QPlainTextEdit *>(QStringLiteral("plugin.beta.status.activity"));
        check("same local IDs are isolated", text(alphaText) == QStringLiteral("Note 你好 VEdit") &&
            text(betaText) == QStringLiteral("beta command"));
        shell.setProjectRoot(scratch.path());
        QApplication::processEvents();
        check("workspace change reaches both plugins", text(alphaText) == QStringLiteral("Project ") + scratch.path() &&
            text(betaText) == text(alphaText));
        const QString file = scratch.filePath(QStringLiteral("demo.sv"));
        check("opened actual editor file", put(file, QByteArray("module demo; endmodule\n")) && shell.openPaths({file}));
        QApplication::processEvents();
        check("active editor file event", text(alphaText) == QStringLiteral("Active ") + file);
        check("saved editor file", shell.editorArea()->activePane()->saveFile());
        QApplication::processEvents();
        check("successful document save event", text(alphaText) == QStringLiteral("Saved ") + file);
        if (qEnvironmentVariableIsSet("VEDIT_PLUGIN_CAPTURE")) {
            trigger(shell, "beta.show");
            if (auto *input = shell.findChild<QLineEdit *>(QStringLiteral("plugin.alpha.status.note"))) {
                input->setText(QStringLiteral("Ready for review"));
                QTest::keyClick(input, Qt::Key_Return);
            }
            QApplication::processEvents();
            check("captured rendered workbench", shell.grab().save(qEnvironmentVariable("VEDIT_PLUGIN_CAPTURE")));
        }

        trigger(shell, "alpha.run");
        checkWait("process receives cwd and environment and reports exit status", [&] {
            return text(alphaText) == QStringLiteral("Exit 0");
        });
        check("process streams stdout with literal argv", terminalContains(shell, "plugin child ; $literal"));
        check("process streams stderr", terminalContains(shell, "fixture stderr"));
        check("failed registration output did not leak", !terminalContains(shell, "REJECTED_OUTPUT"));
        trigger(shell, "alpha.cancel");
        checkWait("process cancellation reports negative status", [&] { return text(alphaText) == QStringLiteral("Exit -1"); });
        trigger(shell, "beta.hold-child");
        const QString betaPid = beta + QStringLiteral("/held-child.pid");
        checkWait("independent plugin descendant started", [&] { return childIsLive(readPid(betaPid)); });
        shutdownChild = readPid(betaPid);

        trigger(shell, "alpha.wrapper");
        checkWait("wrapper exit status preserved", [&] { return text(alphaText) == QStringLiteral("Exit 19"); });
        check("wrapper exit output preserved", terminalContains(shell, "wrapper exited"));
        const qint64 shortChild = readPid(first + QStringLiteral("/short-child.pid"));
        checkWait("wrapper exit kills its same-group descendant", [&] {
            return shortChild > 0 && !childIsLive(shortChild);
        });
        check("wrapper exit leaves independent plugin running", childIsLive(shutdownChild));

        trigger(shell, "alpha.hold-child");
        const QString alphaPid = first + QStringLiteral("/held-child.pid");
        checkWait("plugin cancellation descendant started", [&] { return childIsLive(readPid(alphaPid)); });
        const qint64 heldChild = readPid(alphaPid);
        trigger(shell, "alpha.stop-child");
        checkWait("cancellation kills the same-group descendant", [&] {
            return heldChild > 0 && !childIsLive(heldChild) && text(alphaText) == QStringLiteral("Exit -1");
        });
        check("cancellation leaves independent plugin running", childIsLive(shutdownChild));
        if (auto *queued = command(shell, "beta.run")) {
            queued->trigger();
        }
    }
    QApplication::processEvents();
    checkWait("plugin shutdown kills its remaining descendant", [&] {
        return shutdownChild > 0 && !childIsLive(shutdownChild);
    });
    check("successful starts stopped before unloading", QFile::exists(first + QStringLiteral("/stopped")) &&
        QFile::exists(beta + QStringLiteral("/stopped")));
    check("action and widget revoked at shutdown", !pluginAction && !pluginDock &&
        !shell.panels()->contains(QStringLiteral("plugin.alpha.status")) &&
        shell.commands()->action(QStringLiteral("view.panel.plugin.alpha.status")) == nullptr);
    const QString versioned = scratch.filePath(QStringLiteral("versioned"));
    const auto alphaV2 = provider(versioned, QStringLiteral("alpha"), QString::fromLocal8Bit(argv[1]));
    const auto betaV2 = provider(versioned, QStringLiteral("beta"), QString::fromLocal8Bit(argv[2]));
    const auto runtime = QStringLiteral("vedit-linux-x86_64-v1");
    const auto palette = versioned + QStringLiteral("/palette");
    const auto badPalette = versioned + QStringLiteral("/bad-palette");
    const QJsonObject paletteResource{{"editor", QJsonObject{{"palette", "palette.txt"}}}};
    const QJsonObject incompleteResources{{"editor", QJsonObject{{"palette", "palette.txt"},
                                                                    {"missing", "missing.txt"}}}};
    check("installed generic resource fixtures",
          versionedManifest(palette, "palette", "beta", false, runtime, paletteResource) &&
          put(palette + QStringLiteral("/palette.txt"), "colors") &&
          versionedManifest(badPalette, "bad-palette", "beta", false, runtime, incompleteResources) &&
          put(badPalette + QStringLiteral("/palette.txt"), "colors"));
    check("installed versioned graph fixtures", versionedManifest(alphaV2, "alpha", "beta", true) &&
        versionedManifest(betaV2, "beta", {}, true) &&
        versionedManifest(versioned + "/profile", "profile", "beta", false) &&
        versionedManifest(versioned + "/unrelated", "unrelated", "alpha", false) &&
        versionedManifest(versioned + "/unsupported", "unsupported", "beta", false, "old-runtime") &&
        versionedManifest(versioned + "/missing", "missing", "absent", false));
    qputenv("VEDIT_PLUGIN_PATH", versioned.toUtf8());
    {
        PluginHost host(shell);
        host.discover();
        check("dependency activates before alphabetically earlier consumer", command(shell, "alpha.show") &&
            command(shell, "beta.show"));
        trigger(shell, "beta.resources");
        check("resource lookup sees only active direct dependents", QFile::exists(betaV2 + "/resource-profile") &&
            !QFile::exists(betaV2 + "/resource-unrelated") && !QFile::exists(betaV2 + "/resource-unsupported") &&
            !QFile::exists(betaV2 + "/resource-missing"));
        check("generic resource lookup sees a valid file and rejects an incomplete contributor",
              QFile::exists(betaV2 + "/palette-palette") && !QFile::exists(betaV2 + "/palette-bad-palette"));
    }
    check("provider failure requested", put(betaV2 + "/reject", {}));
    {
        PluginHost host(shell);
        host.discover();
        check("failed native provider disables pinned dependents without legacy fallback",
            !command(shell, "alpha.show") && !command(shell, "beta.show"));
    }
    return failures == 0 ? 0 : 1;
}
