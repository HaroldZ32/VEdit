#include "plugin_wire.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QString>

using namespace Qt::StringLiterals;
using namespace vedit::plugins::wire;

namespace {

QJsonObject parse(const QByteArray &json)
{
    const auto document = QJsonDocument::fromJson(json);
    if (!document.isObject()) qFatal("Bad catalog test fixture");
    return document.object();
}

void require(bool condition, const char *description)
{
    if (!condition) qFatal("Plugin protocol catalog: %s", description);
}

} // namespace

int main()
{
    require(limit(u"frameBytes") == 1048576, "frame cap drifted");
    require(errorCode(u"invalidParams") == -32602, "wrong parameter error code");
    require(validId(QJsonValue(u"0"_s)), "string ID rejected");
    require(validId(QJsonValue(9007199254740991LL)), "maximum ID rejected");
    require(!validId(QJsonValue(9007199254740992LL)), "unsafe numeric ID accepted");
    require(!validId(QJsonValue(1.5)), "fractional ID accepted");
    require(!validId(QJsonValue(true)), "boolean ID accepted");
    require(!validId(QJsonValue(QString())), "empty ID accepted");
    require(!validateParams(u"missing", QJsonObject{}), "unknown method accepted");
    require(validateParams(u"command.register", parse(R"({"id":"show","title":"Show"})")),
            "valid registration rejected");
    require(!validateParams(u"command.register", parse(R"({"id":"show\n","title":"Show"})")),
            "unqualified local ID accepted");
    require(!validateParams(u"command.register", parse(R"({"id":"show","title":"Show","extra":0})")),
            "unknown command parameter accepted");
    require(validateParams(u"dock.create", parse(R"({"id":"browser","title":"Browser","controls":[
        {"id":"hierarchy","type":"tree","columns":["Name"],"rows":[
        {"id":"top","cells":["top"],"children":[{"id":"leaf","cells":["leaf"]}]}]}]})")),
        "valid nested tree rejected");
    require(!validateParams(u"dock.create", parse(R"({"id":"browser","title":"Browser","controls":[
        {"id":"table","type":"table","columns":["Name"],"rows":[
        {"id":"top","cells":["top"],"children":[]}]}]})")), "nested table accepted");
    require(validateParams(u"editor.activeChanged", parse(R"({"path":null})")), "nullable path rejected");
    require(validateParams(u"tool.run", parse(R"({"program":"/bin/echo","args":[""],"env":{"LANG":"C"}})")),
            "valid tool arguments rejected");
    require(!validateParams(u"tool.run", parse(R"({"program":"bin/echo","args":[]})")), "relative tool path accepted");
    require(validateParams(u"tool.exited", parse(R"({"id":"1","status":"cancelled","exitCode":null})")),
            "valid tool cancellation rejected");
    require(!validateParams(u"tool.exited", parse(R"({"id":"1","status":"cancelled","exitCode":0})")),
            "unexpected cancellation exit code accepted");
    require(validateResult(u"initialize", parse(R"({"protocolVersion":1})")), "v1 handshake rejected");
    require(!validateResult(u"initialize", parse(R"({"protocolVersion":2})")), "v2 handshake accepted");
    require(validateResult(u"dock.show", QJsonValue::Null), "null mutation result rejected");
    require(!validateResult(u"editor.saved", QJsonValue::Null), "notification result accepted");
}
