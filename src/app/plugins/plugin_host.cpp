#include "plugin_host.h"

#include "app_shell.h"
#include "editor_area.h"
#include "package_graph.h"
#include "plugin_discovery.h"
#include "plugin_instance.h"

#include <algorithm>

namespace vedit::app {

QString activePluginFile(const ApplicationShell &shell)
{
    const auto *pane = shell.editorArea()->activePane();
    return pane ? pane->currentFilePath() : QString();
}

PluginHost::PluginHost(ApplicationShell &shell) : shell_(shell) {}

PluginHost::~PluginHost()
{
    QObject::disconnect(&shell_, nullptr, this, nullptr);
    while (!plugins_.empty()) {
        plugins_.pop_back();
    }
}

void PluginHost::discover()
{
    const auto candidates = discoverPluginManifests();
    const auto graph = plugins::resolvePluginGraph(candidates);
    for (auto it = graph.rejected.cbegin(); it != graph.rejected.cend(); ++it) {
        qWarning("PLUGIN rejected id=%s reason=%s", qPrintable(it.key()), qPrintable(it.value()));
    }
    for (const auto &manifest : graph.ordered) {
        if (active_.contains(manifest.id)) {
            continue;
        }
        if (manifest.legacy) {
            // Unversioned installations used the first provider that started successfully.
            for (const auto &candidate : candidates) {
                if (candidate.legacy && candidate.id == manifest.id && activate(candidate)) {
                    break;
                }
            }
        } else {
            activate(manifest);
        }
    }
}

bool PluginHost::activate(const plugins::PluginManifest &manifest)
{
    for (const auto &dep : manifest.dependencies) {
        if (!active_.contains(dep.id)) {
            qWarning("PLUGIN rejected id=%s reason=dependency %s did not activate",
                     qPrintable(manifest.id), qPrintable(dep.id));
            return false;
        }
    }
    if (manifest.library.isEmpty()) {
        qInfo("PLUGIN loaded id=%s kind=resources", qPrintable(manifest.id));
    } else {
        auto instance = std::make_unique<PluginInstance>(shell_, *this, manifest);
        if (!instance->load()) {
            return false;
        }
        plugins_.push_back(std::move(instance));
        qInfo("PLUGIN loaded id=%s", qPrintable(manifest.id));
    }
    active_.insert(manifest.id, manifest);
    return true;
}

void PluginHost::visitResources(const QString &provider, const QStringList &key,
                                VeditPluginResourceVisitorV1 visitor, void *data) const
{
    const auto resourceKey = key.join(QLatin1Char('.'));
    for (const auto &manifest : active_) {
        const auto fromProvider = [&provider](const auto &dep) { return dep.id == provider; };
        if (std::none_of(manifest.dependencies.cbegin(), manifest.dependencies.cend(), fromProvider)) {
            continue;
        }
        const auto relative = manifest.contributions.constFind(resourceKey);
        if (relative == manifest.contributions.cend()) {
            continue;
        }
        const QString path = plugins::pluginResource(manifest.root, relative.value());
        if (path.isEmpty()) {
            qWarning("PLUGIN ignoring unavailable resource id=%s key=%s", qPrintable(manifest.id),
                     qPrintable(resourceKey));
            continue;
        }
        const QByteArray id = manifest.id.toUtf8();
        const QByteArray root = manifest.root.toUtf8();
        const QByteArray resource = path.toUtf8();
        visitor(data, id.constData(), root.constData(), resource.constData());
    }
}

void PluginHost::sendInitialContext()
{
    if (observing_ || plugins_.empty()) {
        return;
    }
    observing_ = true;
    connect(&shell_, &ApplicationShell::projectRootChanged, this, [this] {
        for (const auto &plugin : plugins_) {
            plugin->enqueue(VEDIT_PLUGIN_EVENT_PROJECT_CHANGED);
        }
    });
    connect(&shell_, &ApplicationShell::activeEditorChanged, this,
            [this, last = activePluginFile(shell_)]() mutable {
        const QString file = activePluginFile(shell_);
        if (last == file) {
            return;
        }
        last = file;
        for (const auto &plugin : plugins_) {
            plugin->enqueue(VEDIT_PLUGIN_EVENT_ACTIVE_FILE_CHANGED);
        }
    });
    connect(&shell_, &ApplicationShell::documentSaved, this, [this](const QString &path) {
        for (const auto &plugin : plugins_) {
            plugin->enqueue(VEDIT_PLUGIN_EVENT_DOCUMENT_SAVED, {}, {}, path);
        }
    });
    for (const auto &plugin : plugins_) {
        plugin->enqueue(VEDIT_PLUGIN_EVENT_PROJECT_CHANGED);
        plugin->enqueue(VEDIT_PLUGIN_EVENT_ACTIVE_FILE_CHANGED);
    }
}

} // namespace vedit::app
