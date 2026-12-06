#pragma once

#include "package_manifest.h"

#include "plugin_services.h"

#include <QMap>
#include <QObject>
#include <QSet>

namespace vedit::app {

class ApplicationShell;
class PluginEndpoint;

class PluginHost final : public QObject {
public:
    explicit PluginHost(ApplicationShell &shell);
    ~PluginHost() override;
    void discover();
    void shutdown(std::function<void()> done);

private:
    void advance();
    void startEndpoint(const plugins::PluginManifest &manifest);
    void endpointClosed(const QString &id, const QString &reason);
    void endpointFinished(const QString &id);
    void dispatch(const plugins::PluginManifest &manifest, const QString &method,
                  const QJsonObject &params, plugins::PluginServices::Reply reply,
                  plugins::PluginServices::Reject reject);

    plugins::PluginServices services_;
    QList<plugins::PluginManifest> ordered_;
    QMap<QString, plugins::PluginManifest> active_;
    QMap<QString, PluginEndpoint *> endpoints_;
    QSet<QString> failed_;
    std::function<void()> shutdownDone_;
    bool discovered_ = false;
    bool contextSent_ = false;
    bool stopping_ = false;
};

} // namespace vedit::app
