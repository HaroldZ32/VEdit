#include <QByteArray>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <cstdio>
#include <cstdlib>
#include <signal.h>
#include <unistd.h>

namespace {

QJsonObject readMessage(QFile &input)
{
    return QJsonDocument::fromJson(input.readLine()).object();
}

void writeBytes(const QByteArray &bytes, FILE *file = stdout)
{
    std::fwrite(bytes.constData(), 1, static_cast<size_t>(bytes.size()), file);
    std::fflush(file);
}

QByteArray frame(QJsonObject message)
{
    message.insert("jsonrpc", "2.0");
    return QJsonDocument(message).toJson(QJsonDocument::Compact) + '\n';
}

QByteArray request(const QJsonValue &id, const char *method, const QJsonObject &params = {})
{
    return frame({{"id", id}, {"method", QLatin1String(method)}, {"params", params}});
}

bool marker(const QString &root, const char *name, const QByteArray &text = "ok")
{
    QFile file(root + '/' + QLatin1String(name));
    return file.open(QIODevice::WriteOnly) && file.write(text) == text.size();
}

[[noreturn]] void hold()
{
    for (;;) {
        ::pause();
    }
}

int groupFixture(const QString &root)
{
    ::signal(SIGTERM, SIG_IGN);
    const auto child = ::fork();
    if (child < 0) {
        return 20;
    }
    if (child == 0) {
        hold();
    }
    return marker(root, "child", QByteArray::number(child)) ? 0 : 21;
}

int fillPipe(const QString &id)
{
    if (id == QStringLiteral("oversize")) {
        writeBytes(QByteArray(1024 * 1024 + 1, 'x'));
    } else if (id == QStringLiteral("duplicate")) {
        const auto message = request(13, "editor.context");
        writeBytes(message + message);
    } else {
        QByteArray batch;
        for (int i = 0; i < 16; ++i) {
            batch += request(i, "editor.context");
        }
        writeBytes(batch);
    }
    hold();
}

bool checkServiceErrors(QFile &input)
{
    writeBytes("{\n" + request("method", "bogus") + request("bad", "dock.create") +
               request("phase", "dock.show", {{"id", "fixture"}}));
    return readMessage(input).value("error").toObject().value("code").toInt() == -32700 &&
           readMessage(input).value("error").toObject().value("code").toInt() == -32601 &&
           readMessage(input).value("error").toObject().value("code").toInt() == -32602 &&
           readMessage(input).value("error").toObject().value("code").toInt() == -32004;
}

int session(QFile &input, const QString &id, const QString &root)
{
    while (true) {
        const auto message = readMessage(input);
        const auto method = message.value("method").toString();
        if (method == QStringLiteral("editor.projectChanged") && id == QStringLiteral("valid")) {
            writeBytes(request("profiles", "resource.list", {{"key", "fixture.profile"}}));
            auto response = readMessage(input);
            while (response.contains("method")) {
                response = readMessage(input);
            }
            const auto resources = response.value("result").toObject().value("resources").toArray();
            if (resources.size() != 1 || resources.first().toObject().value("pluginId") != QStringLiteral("profile") ||
                !marker(root, "profiles")) {
                return 30;
            }
        } else if (method == QStringLiteral("command.invoked") && id == QStringLiteral("crash")) {
            std::abort();
        } else if (method == QStringLiteral("command.invoked") && id == QStringLiteral("eof")) {
            writeBytes("{");
            ::close(STDOUT_FILENO);
            hold();
        } else if (method == QStringLiteral("shutdown")) {
            if (!marker(root, "shutdown")) {
                return 31;
            }
            if (id == QStringLiteral("group")) {
                hold();
            }
            writeBytes(frame({{"id", message.value("id")}, {"result", QJsonValue::Null}}));
            return 0;
        } else if (message.isEmpty()) {
            return 32;
        }
    }
}

} // namespace

int main()
{
    QFile input;
    if (!input.open(stdin, QIODevice::ReadOnly)) {
        return 1;
    }
    const auto initialize = readMessage(input);
    const auto params = initialize.value("params").toObject();
    const auto id = params.value("pluginId").toString();
    const auto root = params.value("pluginRoot").toString();
    if (initialize.value("method") != QStringLiteral("initialize") || params.value("protocolVersion").toInt() != 1 ||
        id.isEmpty() || root.isEmpty()) {
        return 2;
    }
    if (id == QStringLiteral("oversize") || id == QStringLiteral("duplicate") || id == QStringLiteral("backpressure")) {
        return fillPipe(id);
    }
    if (id == QStringLiteral("reentrant")) {
        writeBytes(request(21, "editor.context"));
        for (int i = 0; i < 200 && !QFile::exists(root + "/dispatching"); ++i) {
            ::usleep(10000);
        }
        return QFile::exists(root + "/dispatching") ? 0 : 7;
    }
    if (id == QStringLiteral("valid") && !checkServiceErrors(input)) {
        return 3;
    }
    if (id == QStringLiteral("group") && groupFixture(root) != 0) {
        return 4;
    }
    if (!marker(root, "started")) {
        return 5;
    }
    const auto registration = request(initialize.value("id"), "command.register", {{"id", "probe"}, {"title", "Probe"}});
    if (id == QStringLiteral("valid")) {
        writeBytes(QByteArray(100 * 1024, 'd'), stderr);
        writeBytes(registration.first(6));
        ::usleep(30000);
        writeBytes(registration.sliced(6));
    } else {
        writeBytes(registration);
    }
    const auto reply = readMessage(input);
    if (reply.value("id") != initialize.value("id") || !reply.value("result").isNull() || !marker(root, "registered")) {
        return 6;
    }
    if (id == QStringLiteral("timeout")) {
        hold();
    }
    writeBytes(frame({{"id", initialize.value("id")},
                      {"result", QJsonObject{{"protocolVersion", id == QStringLiteral("reject") ? 2 : 1}}}}));
    return session(input, id, root);
}
