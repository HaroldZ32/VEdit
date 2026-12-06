#pragma once

#include <QJsonObject>
#include <QJsonValue>
#include <QString>

#include <functional>
#include <memory>

namespace vedit::app {
class ApplicationShell;
}

namespace vedit::plugins {

class PluginServices {
public:
    using Emit = std::function<void(const QString &, const QJsonObject &)>;
    using Reply = std::function<void(const QJsonValue &)>;
    using Reject = std::function<void(int, const QString &)>;

    explicit PluginServices(app::ApplicationShell &shell);
    ~PluginServices();
    void attach(const QString &pluginId, const QString &pluginRoot, Emit emitEvent);
    void activate(const QString &pluginId);
    void sendInitialContext();
    void detach(const QString &pluginId);
    void dispatch(const QString &pluginId, const QString &method, const QJsonObject &params,
                  Reply reply, Reject reject);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace vedit::plugins
