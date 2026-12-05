#pragma once

#include "package_manifest.h"

#include <vedit/plugin_v1.h>

#include <QMap>
#include <QObject>

#include <memory>
#include <vector>

namespace vedit::app {

class ApplicationShell;
class PluginInstance;

class PluginHost final : public QObject {
public:
    explicit PluginHost(ApplicationShell &shell);
    ~PluginHost() override;

    void discover();
    void sendInitialContext();
    void visitResources(const QString &provider, const QStringList &key,
                        VeditPluginResourceVisitorV1 visitor, void *data) const;

private:
    bool activate(const plugins::PluginManifest &manifest);

    ApplicationShell &shell_;
    QMap<QString, plugins::PluginManifest> active_;
    std::vector<std::unique_ptr<PluginInstance>> plugins_;
    bool observing_ = false;
};

} // namespace vedit::app
