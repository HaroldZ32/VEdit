#include "plugin_endpoint.h"

#include "plugin_wire.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QPointer>
#include <QStringDecoder>

#include <utility>

namespace vedit::app {
namespace wire = plugins::wire;
namespace {

QByteArray idKey(const QJsonValue &id)
{
    return QJsonDocument(QJsonArray{id}).toJson(QJsonDocument::Compact);
}

bool isMethod(const QJsonObject &operation, QStringView sender, QStringView kind)
{
    return operation.value("sender").toString() == sender && operation.value("kind").toString() == kind;
}

} // namespace

void PluginEndpoint::receiveFrame(const QByteArray &payload)
{
    QStringDecoder decoder(QStringConverter::Utf8, QStringConverter::Flag::Stateless);
    const QString decoded = decoder.decode(payload);
    Q_UNUSED(decoded);
    const auto document = QJsonDocument::fromJson(payload);
    if (decoder.hasError() || document.isNull()) {
        const bool validScalar = !decoder.hasError() &&
            QJsonDocument::fromJson('[' + payload + ']').array().size() == 1;
        sendError(QJsonValue::Null, wire::errorCode(validScalar ? u"invalidRequest" : u"parseError"),
                  validScalar ? QStringLiteral("expected a JSON object") : QStringLiteral("invalid UTF-8 JSON"));
        return;
    }
    const auto message = document.object();
    const auto id = message.value("id");
    const bool validVersion = message.value("jsonrpc") == wire::catalog().value("jsonrpc");
    if (validVersion && message.contains("method")) {
        receiveRequest(message);
    } else if (validVersion && (message.contains("result") || message.contains("error"))) {
        receiveResponse(message);
    } else {
        const bool knownId = wire::validId(id);
        if (knownId && requests_.contains(idKey(id))) {
            fail(QStringLiteral("duplicate in-flight request ID"));
            return;
        }
        sendError(knownId ? id : QJsonValue::Null, wire::errorCode(u"invalidRequest"),
                  QStringLiteral("invalid JSON-RPC envelope"));
    }
}

void PluginEndpoint::receiveRequest(const QJsonObject &message)
{
    const auto id = message.value("id");
    const bool validId = wire::validId(id);
    const auto key = validId ? idKey(id) : QByteArray{};
    if (validId && requests_.contains(key)) {
        fail(QStringLiteral("duplicate in-flight request ID"));
        return;
    }
    const auto method = message.value("method").toString();
    if (method.isEmpty() || message.contains("result") || message.contains("error") ||
        (!id.isUndefined() && !validId)) {
        sendError(validId ? id : QJsonValue::Null, wire::errorCode(u"invalidRequest"),
                  QStringLiteral("invalid request envelope"));
        return;
    }
    if (id.isUndefined()) {
        return;
    }
    const auto operation = wire::operation(method);
    if (!isMethod(operation, u"plugin", u"request")) {
        sendError(id, wire::errorCode(u"methodNotFound"), QStringLiteral("unknown plugin request"));
        return;
    }
    const QJsonValue phase = phase_ == Phase::Starting ? QStringLiteral("starting") :
                            phase_ == Phase::Active ? QStringLiteral("active") : QStringLiteral("stopping");
    if (!operation.value("phases").toArray().contains(phase) ||
        (phase_ == Phase::Starting && !initializeSent_)) {
        sendError(id, wire::errorCode(u"wrongPhase"), QStringLiteral("request unavailable in this phase"));
        return;
    }
    const auto params = message.value("params");
    if (!wire::validateParams(method, params)) {
        sendError(id, wire::errorCode(u"invalidParams"), QStringLiteral("parameters do not match the catalog"));
        return;
    }
    if (requests_.size() >= wire::limit(u"pendingRequests") ||
        key.size() + pendingIdBytes_ > wire::limit(u"outgoingBytes")) {
        sendError(id, wire::errorCode(u"limitExceeded"), QStringLiteral("too many pending requests"));
        return;
    }
    const auto serial = ++requestSerial_;
    requests_.insert(key, serial);
    pendingIdBytes_ += key.size();
    const QPointer<PluginEndpoint> session(this);
    callbacks_.dispatch(method, params.toObject(),
        [session, key, serial, id, method](const QJsonValue &result) {
            if (session) {
                if (wire::validateResult(method, result)) {
                    session->complete(key, serial, id, result);
                } else {
                    session->complete(key, serial, id, {}, wire::errorCode(u"internalError"),
                                      QStringLiteral("invalid host service result"));
                }
            }
        },
        [session, key, serial, id](int code, const QString &error) {
            if (session) {
                session->complete(key, serial, id, {}, code, error);
            }
        });
}

void PluginEndpoint::receiveResponse(const QJsonObject &message)
{
    const auto id = message.value("id");
    const auto result = message.value("result");
    const bool hasError = message.contains("error");
    if (phase_ == Phase::Starting && id == QJsonValue(1) && initializeSent_) {
        if (hasError || !wire::validateResult(u"initialize", result)) {
            fail(QStringLiteral("initialize rejected or invalid response"));
            return;
        }
        phase_ = Phase::Active;
        deadline_.stop();
        callbacks_.ready();
    } else if (phase_ == Phase::Stopping && id == QJsonValue(2) && !hasError &&
               wire::validateResult(u"shutdown", result)) {
        process_.closeWriteChannel();
    }
}

void PluginEndpoint::notify(const QString &method, const QJsonObject &params)
{
    if (phase_ == Phase::Active && isMethod(wire::operation(method), u"host", u"notification") &&
        wire::validateParams(method, params)) {
        send({{"method", method}, {"params", params}});
    }
}

void PluginEndpoint::complete(const QByteArray &key, quint64 serial, const QJsonValue &id,
                              const QJsonValue &result, int code, const QString &error)
{
    const auto pending = requests_.constFind(key);
    if (pending == requests_.cend() || pending.value() != serial) {
        return;
    }
    requests_.remove(key);
    pendingIdBytes_ -= key.size();
    if (code != 0) {
        sendError(id, code, error);
    } else {
        send({{"id", id}, {"result", result}});
    }
}

void PluginEndpoint::sendError(const QJsonValue &id, int code, const QString &message)
{
    send({{"id", id}, {"error", QJsonObject{{"code", code}, {"message", message}}}});
}

void PluginEndpoint::send(QJsonObject object)
{
    if (phase_ == Phase::Closed) {
        return;
    }
    object.insert(QStringLiteral("jsonrpc"), wire::catalog().value("jsonrpc"));
    auto bytes = QJsonDocument(object).toJson(QJsonDocument::Compact);
    if (bytes.size() > wire::limit(u"frameBytes") ||
        process_.bytesToWrite() + bytes.size() + 1 > wire::limit(u"outgoingBytes")) {
        fail(QStringLiteral("outgoing frame or queue exceeded limit"));
        return;
    }
    bytes.append('\n');
    if (process_.write(bytes) != bytes.size()) {
        fail(QStringLiteral("could not queue RPC frame"));
    }
}

} // namespace vedit::app
