#include "plugin_host.h"

#include "app_shell.h"
#include "editor_area.h"
#include "plugin_instance.h"

#include <QSet>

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
    QSet<QString> loaded;
    for (auto manifest : discoverPluginManifests()) {
        const QString id = manifest.id;
        if (loaded.contains(id)) {
            qWarning("PLUGIN duplicate id=%s ignored", qPrintable(id));
            continue;
        }
        auto instance = std::make_unique<PluginInstance>(shell_, std::move(manifest));
        if (instance->load()) {
            loaded.insert(id);
            plugins_.push_back(std::move(instance));
            qInfo("PLUGIN loaded id=%s", qPrintable(id));
        }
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
