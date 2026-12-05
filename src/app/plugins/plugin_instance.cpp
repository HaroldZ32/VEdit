#include "plugin_instance.h"

#include "app_shell.h"
#include "command_registry.h"
#include "panel_registry.h"
#include "plugin_host.h"

#include <QMetaObject>
#include <QRegularExpression>
#include <QThread>

#include <algorithm>
#include <utility>

namespace vedit::app {
namespace {

bool validLocalId(const QString &id)
{
    static const QRegularExpression pattern(QStringLiteral("\\A[A-Za-z0-9][A-Za-z0-9_.-]*\\z"));
    return pattern.match(id).hasMatch();
}

} // namespace

PluginInstance::PluginInstance(ApplicationShell &shell, const PluginHost &owner,
                               plugins::PluginManifest manifest)
    : shell_(shell), owner_(owner), manifest_(std::move(manifest)), library_(manifest_.library),
      host_{VEDIT_PLUGIN_ABI_V1, sizeof(VeditHostV1), this, addCommand, addPanel, addControl,
            setControlText, showPanel, startProcess, stopProcess, writeOutput, addQtPanel, visitResources},
      process_([this](const QByteArray &bytes) { appendPluginOutput(shell_, bytes, previousOutputByte_); },
               [this](int32_t status) { enqueue(VEDIT_PLUGIN_EVENT_PROCESS_EXITED, {}, {}, {}, status); })
{
    library_.setLoadHints(QLibrary::ResolveAllSymbolsHint);
}

PluginInstance::~PluginInstance()
{
    const bool committed = phase_ == Phase::Active;
    phase_ = Phase::Stopping;
    events_.clear();
    process_.shutdown();
    if (committed) {
        for (const auto &command : commands_) {
            shell_.commands()->remove(qualified(command.id));
        }
        for (const auto &panel : panels_) {
            const QString id = qualified(panel.id);
            shell_.commands()->remove(QStringLiteral("view.panel.") + id);
            shell_.panels()->removePanel(id);
        }
        stagingRoot_.reset();
        stop();
    }
    if (library_.isLoaded()) {
        library_.unload();
    }
}

bool PluginInstance::load()
{
    const auto reject = [this](const QString &reason) {
        qWarning("PLUGIN rejected id=%s reason=%s", qPrintable(manifest_.id), qPrintable(reason));
        return false;
    };
    const auto query = reinterpret_cast<VeditPluginQueryV1>(library_.resolve("vedit_plugin_query_v1"));
    if (!query) {
        return reject(library_.errorString());
    }
    try {
        api_ = query();
    } catch (...) {
        return reject(QStringLiteral("query threw an exception"));
    }
    const QByteArray id = manifest_.id.toUtf8();
    if (!api_ || api_->abi_version != VEDIT_PLUGIN_ABI_V1 || api_->struct_size < sizeof(*api_) ||
        !api_->id || id != api_->id || !api_->start || !api_->event || !api_->stop) {
        return reject(QStringLiteral("invalid ABI descriptor"));
    }
    phase_ = Phase::Registering;
    int32_t result = VEDIT_PLUGIN_ERROR;
    try {
        const QByteArray root = manifest_.root.toUtf8();
        result = api_->start(&host_, root.constData(), &state_);
    } catch (...) {
        qWarning("PLUGIN start threw id=%s", qPrintable(manifest_.id));
    }
    if (result != VEDIT_PLUGIN_OK || registrationFailed_) {
        phase_ = Phase::Stopping;
        stagingRoot_.reset();
        if (state_ || result == VEDIT_PLUGIN_OK) {
            stop();
        }
        return reject(registrationFailed_ ? QStringLiteral("invalid registration")
                                          : QStringLiteral("start failed (%1)").arg(result));
    }
    phase_ = Phase::Active;
    commit();
    return true;
}

bool PluginInstance::allowsUi() const
{
    return QThread::currentThread() == thread() &&
        (phase_ == Phase::Registering || phase_ == Phase::Active);
}

int32_t PluginInstance::invalidRegistration()
{
    registrationFailed_ = true;
    return VEDIT_PLUGIN_ERROR;
}

QString PluginInstance::qualified(const QString &id) const
{
    return QStringLiteral("plugin.") + manifest_.id + QLatin1Char('.') + id;
}

PluginPanel *PluginInstance::findPanel(const QString &id)
{
    auto it = std::find_if(panels_.begin(), panels_.end(), [&](const auto &panel) {
        return panel.id == id;
    });
    return it == panels_.end() ? nullptr : &*it;
}

int32_t PluginInstance::addCommand(void *context, const char *id, const char *label)
{
    auto &self = *static_cast<PluginInstance *>(context);
    if (!self.allowsUi() || self.phase_ != Phase::Registering) {
        return VEDIT_PLUGIN_ERROR;
    }
    const QString localId = QString::fromUtf8(id);
    const QString text = QString::fromUtf8(label);
    if (!validLocalId(localId) || text.trimmed().isEmpty() ||
        self.shell_.commands()->action(self.qualified(localId)) ||
        std::any_of(self.commands_.cbegin(), self.commands_.cend(), [&](const auto &command) {
            return command.id == localId;
        })) {
        return self.invalidRegistration();
    }
    self.commands_.append({localId, text});
    return VEDIT_PLUGIN_OK;
}

int32_t PluginInstance::addPanel(void *context, const char *id, const char *title)
{
    auto &self = *static_cast<PluginInstance *>(context);
    if (!self.allowsUi() || self.phase_ != Phase::Registering) {
        return VEDIT_PLUGIN_ERROR;
    }
    const QString localId = QString::fromUtf8(id);
    const QString text = QString::fromUtf8(title);
    const QString panelId = self.qualified(localId);
    if (!validLocalId(localId) || text.trimmed().isEmpty() || self.findPanel(localId) ||
        self.shell_.panels()->contains(panelId) ||
        self.shell_.commands()->action(QStringLiteral("view.panel.") + panelId)) {
        return self.invalidRegistration();
    }
    self.panels_.append({localId, text, {}, false, std::nullopt});
    return VEDIT_PLUGIN_OK;
}

int32_t PluginInstance::addQtPanel(void *context, const char *id, const char *title,
                                  VeditPluginQtWidgetFactoryV1 factory, void *userData)
{
    auto &self = *static_cast<PluginInstance *>(context);
    if (!self.allowsUi() || self.phase_ != Phase::Registering) {
        return VEDIT_PLUGIN_ERROR;
    }
    if (!factory) {
        return self.invalidRegistration();
    }
    const QString localId = QString::fromUtf8(id);
    if (addPanel(context, id, title) != VEDIT_PLUGIN_OK) {
        return VEDIT_PLUGIN_ERROR;
    }
    self.panels_.last().nativeWidget.emplace();
    if (!self.stagingRoot_) {
        self.stagingRoot_ = std::make_unique<QWidget>();
    }
    // Each factory gets an empty, hidden parent. Only its actual QWidget
    // children can transfer to a dock. Siblings remain staged for cleanup.
    const QPointer<QWidget> parent(new QWidget(self.stagingRoot_.get()));
    void *result = nullptr;
    try {
        result = factory(userData, parent.data());
    } catch (...) {
        qWarning("PLUGIN native panel factory threw id=%s", qPrintable(self.manifest_.id));
    }
    if (parent && result) {
        for (QObject *child : parent->children()) {
            auto *widget = qobject_cast<QWidget *>(child);
            if (widget && static_cast<void *>(widget) == result && !widget->isWindow()) {
                self.findPanel(localId)->nativeWidget = widget;
                return VEDIT_PLUGIN_OK;
            }
        }
    }
    return self.invalidRegistration();
}

void PluginInstance::commit()
{
    int order = 110;
    for (const auto &command : commands_) {
        CommandSpec spec;
        spec.id = qualified(command.id);
        spec.text = command.label;
        spec.menu = QStringLiteral("project");
        spec.order = order++;
        shell_.commands()->add(spec);
        shell_.commands()->setHandler(spec.id, [this, id = command.id] {
            enqueue(VEDIT_PLUGIN_EVENT_COMMAND, id);
        });
    }
    for (auto &panel : panels_) {
        const QString id = qualified(panel.id);
        shell_.panels()->addPanel({id, panel.title, manifest_.id, Qt::RightDockWidgetArea,
                                  [this, panel = &panel] { return createPanel(*panel); }});
        if (panel.showOnStart) {
            shell_.panels()->showPanel(id, &shell_);
        }
    }
    appendPluginOutput(shell_, startupOutput_, previousOutputByte_);
    startupOutput_.clear();
}

void PluginInstance::stop()
{
    try {
        api_->stop(state_);
    } catch (...) {
        qWarning("PLUGIN stop threw id=%s", qPrintable(manifest_.id));
    }
    state_ = nullptr;
}

void PluginInstance::enqueue(uint32_t kind, const QString &id, const QString &panel,
                             const QString &text, int32_t status)
{
    if (phase_ != Phase::Active) {
        return;
    }
    events_.push_back({kind, id.toUtf8(), panel.toUtf8(), text.toUtf8(),
                       shell_.projectRoot().toUtf8(), activePluginFile(shell_).toUtf8(), status});
    if (!deliveryScheduled_) {
        deliveryScheduled_ = true;
        QMetaObject::invokeMethod(this, [this] { deliver(); }, Qt::QueuedConnection);
    }
}

void PluginInstance::deliver()
{
    while (!events_.empty()) {
        const PluginEvent event = std::move(events_.front());
        events_.pop_front();
        const VeditPluginEventV1 data{sizeof(VeditPluginEventV1), event.kind, event.id.constData(),
            event.panel.constData(), event.text.constData(), event.project.constData(),
            event.activeFile.constData(), event.status};
        try {
            api_->event(state_, &data);
        } catch (...) {
            qWarning("PLUGIN event threw id=%s kind=%u", qPrintable(manifest_.id), event.kind);
        }
    }
    deliveryScheduled_ = false;
}

int32_t PluginInstance::startProcess(void *context, const VeditPluginProcessV1 *request)
{
    auto &self = *static_cast<PluginInstance *>(context);
    return self.allowsUi() && self.phase_ == Phase::Active ? self.process_.start(request)
                                                          : VEDIT_PLUGIN_ERROR;
}

int32_t PluginInstance::stopProcess(void *context)
{
    auto &self = *static_cast<PluginInstance *>(context);
    return self.allowsUi() && self.phase_ == Phase::Active ? self.process_.cancel()
                                                          : VEDIT_PLUGIN_ERROR;
}

int32_t PluginInstance::writeOutput(void *context, const char *text)
{
    auto &self = *static_cast<PluginInstance *>(context);
    if (!self.allowsUi() || text == nullptr) {
        return VEDIT_PLUGIN_ERROR;
    }
    if (self.phase_ == Phase::Registering) {
        self.startupOutput_.append(text);
    } else {
        appendPluginOutput(self.shell_, QByteArray(text), self.previousOutputByte_);
    }
    return VEDIT_PLUGIN_OK;
}

int32_t PluginInstance::visitResources(void *context, const char *key,
                                       VeditPluginResourceVisitorV1 visitor, void *data)
{
    const auto &self = *static_cast<PluginInstance *>(context);
    if (!self.allowsUi() || !key || !visitor) {
        return VEDIT_PLUGIN_ERROR;
    }
    const auto parts = QString::fromUtf8(key).split(QLatin1Char('.'));
    if (parts.contains(QString())) {
        return VEDIT_PLUGIN_ERROR;
    }
    self.owner_.visitResources(self.manifest_.id, parts, visitor, data);
    return VEDIT_PLUGIN_OK;
}

} // namespace vedit::app
