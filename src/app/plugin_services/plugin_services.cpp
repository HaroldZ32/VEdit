#include "plugins/plugin_services.h"

#include "app_shell.h"
#include "command_registry.h"
#include "panel_registry.h"
#include "plugin_controls.h"
#include "plugin_editor.h"
#include "plugin_tool_job.h"
#include "plugin_wire.h"
#include "plugins/plugin_process.h"

#include <QDockWidget>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMap>
#include <QPointer>
#include <QTimer>
#include <QUuid>

#include <map>
#include <utility>

namespace vedit::plugins {
namespace {

struct DockSpec {
    QString title;
    QJsonArray controls;
    qsizetype bytes = 0;
};

struct Seat {
    QString root;
    PluginServices::Emit emitEvent;
    quint64 generation = 0;
    bool active = false;
    QList<std::pair<QString, QString>> commands;
    qsizetype commandBytes = 0;
    QMap<QString, DockSpec> docks;
    qsizetype dockBytes = 0;
    QByteArray startupOutput;
    char previousOutputByte = '\0';
    QPointer<PluginToolJob> job;
    QString jobId;
};

QString qualified(const QString &plugin, const QString &id)
{
    return QStringLiteral("plugin.") + plugin + QLatin1Char('.') + id;
}

QString menuTitle(QString title)
{
    return title.replace(QLatin1Char('&'), QStringLiteral("&&"));
}

} // namespace

struct PluginServices::Impl {
    explicit Impl(app::ApplicationShell &window) : shell(window)
    {
        QObject::connect(&shell, &app::ApplicationShell::projectRootChanged, &events, [this](const QString &root) {
            broadcast(QStringLiteral("editor.projectChanged"), {{QStringLiteral("projectRoot"), nullablePath(root)}});
        });
        QObject::connect(&shell, &app::ApplicationShell::activeEditorChanged, &events, [this] {
            broadcast(QStringLiteral("editor.activeChanged"), {{QStringLiteral("path"), nullablePath(activeEditorPath(shell))}});
        });
        QObject::connect(&shell, &app::ApplicationShell::documentSaved, &events, [this](const QString &path) {
            if (!path.isEmpty()) {
                broadcast(QStringLiteral("editor.saved"), {{QStringLiteral("path"), path}});
            }
        });
    }

    Seat *seatFor(const QString &pluginId)
    {
        const auto found = seats.find(pluginId);
        return found == seats.end() ? nullptr : &found->second;
    }

    void notify(const QString &pluginId, const QString &method, const QJsonObject &params)
    {
        const auto *seat = seatFor(pluginId);
        if (seat && seat->active && seat->emitEvent) {
            const auto emitEvent = seat->emitEvent;
            emitEvent(method, params);
        }
    }

    void queueEvent(const QString &pluginId, const QString &method, const QJsonObject &params)
    {
        if (const auto *seat = seatFor(pluginId); seat && seat->active) {
            QTimer::singleShot(0, &events, [this, pluginId, method, params, generation = seat->generation] {
                if (const auto *current = seatFor(pluginId); current && current->generation == generation) {
                    notify(pluginId, method, params);
                }
            });
        }
    }

    void broadcast(const QString &method, const QJsonObject &params)
    {
        for (const auto &[pluginId, seat] : seats) {
            if (seat.active) {
                queueEvent(pluginId, method, params);
            }
        }
    }

    void sendContext(const QString &pluginId)
    {
        queueEvent(pluginId, QStringLiteral("editor.projectChanged"),
                   {{QStringLiteral("projectRoot"), nullablePath(shell.projectRoot())}});
        queueEvent(pluginId, QStringLiteral("editor.activeChanged"),
                   {{QStringLiteral("path"), nullablePath(activeEditorPath(shell))}});
    }

    void registerCommand(const QJsonObject &params, Seat &seat, const Reply &reply, const Reject &reject)
    {
        const QString id = params.value(QStringLiteral("id")).toString();
        const QString title = params.value(QStringLiteral("title")).toString();
        for (const auto &command : seat.commands) {
            if (id == command.first) {
                reject(-32002, QStringLiteral("This plugin already registered the command ID"));
                return;
            }
        }
        const qsizetype bytes = QJsonDocument(params).toJson(QJsonDocument::Compact).size();
        if (seat.commands.size() >= wire::limit(u"commandsPerPlugin")
            || seat.commandBytes + bytes > wire::limit(u"commandSpecBytesPerPlugin")) {
            reject(-32005, QStringLiteral("Plugin command limit reached"));
        } else if (title.trimmed().isEmpty()) {
            reject(-32602, QStringLiteral("Command title must contain visible text"));
        } else {
            seat.commandBytes += bytes;
            seat.commands.append({id, title});
            reply(QJsonValue::Null);
        }
    }

    void updateDock(const QString &pluginId, const QJsonObject &params, Seat &seat, bool create,
                    const Reply &reply, const Reject &reject)
    {
        const QString id = params.value(QStringLiteral("id")).toString();
        auto found = seat.docks.find(id);
        if (create && found != seat.docks.end()) {
            reject(-32002, QStringLiteral("This plugin already created the dock ID"));
            return;
        }
        if (!create && found == seat.docks.end()) {
            reject(-32003, QStringLiteral("Dock ID does not belong to this plugin"));
            return;
        }
        const QString title = create ? params.value(QStringLiteral("title")).toString() : found->title;
        if (title.trimmed().isEmpty()) {
            reject(-32602, QStringLiteral("Dock title must contain visible text"));
            return;
        }
        if (create && seat.docks.size() >= wire::limit(u"docksPerPlugin")) {
            reject(-32005, QStringLiteral("Plugin dock limit reached"));
            return;
        }
        const auto controls = params.value(QStringLiteral("controls")).toArray();
        QString message;
        if (const int status = validateControlContents(controls, &message); status != 0) {
            reject(status, message);
            return;
        }
        const auto bytes = QJsonDocument(QJsonObject{{QStringLiteral("id"), id}, {QStringLiteral("title"), title},
                                                     {QStringLiteral("controls"), controls}})
                               .toJson(QJsonDocument::Compact).size();
        const auto previousBytes = create ? 0 : found->bytes;
        if (seat.dockBytes - previousBytes + bytes > wire::limit(u"dockSpecBytesPerPlugin")) {
            reject(-32005, QStringLiteral("Plugin dock storage limit reached"));
            return;
        }
        seat.dockBytes += bytes - previousBytes;
        if (create) {
            seat.docks.insert(id, {title, controls, bytes});
        } else {
            *found = {title, controls, bytes};
            if (auto *dock = shell.panels()->dock(qualified(pluginId, id))) {
                static_cast<PluginControls *>(dock->widget())->setControls(controls);
            }
        }
        reply(QJsonValue::Null);
    }

    void runTool(const QString &pluginId, const QJsonObject &params, Seat &seat,
                 const Reply &reply, const Reject &reject)
    {
        if (seat.job) {
            reject(-32002, QStringLiteral("This plugin already has a running tool"));
            return;
        }
        const QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        auto *job = new PluginToolJob([this, pluginId, id](const QString &stream, const QString &text) {
            if (auto *current = seatFor(pluginId); current && current->jobId == id) {
                app::appendPluginOutput(shell, text.toUtf8(), current->previousOutputByte);
                notify(pluginId, QStringLiteral("tool.output"),
                       {{QStringLiteral("id"), id}, {QStringLiteral("stream"), stream}, {QStringLiteral("text"), text}});
            }
        }, [this, pluginId, id](const QString &status, const QJsonValue &exitCode) {
            if (auto *current = seatFor(pluginId); current && current->jobId == id) {
                current->job.clear();
                current->jobId.clear();
                notify(pluginId, QStringLiteral("tool.exited"),
                       {{QStringLiteral("id"), id}, {QStringLiteral("status"), status}, {QStringLiteral("exitCode"), exitCode}});
            }
        });
        const QString root = shell.projectRoot();
        QString error;
        if (!job->prepare(params, root.isEmpty() ? seat.root : root, &error)) {
            delete job;
            reject(-32001, error);
            return;
        }
        seat.job = job;
        seat.jobId = id;
        const QPointer<PluginToolJob> pending(job);
        reply(QJsonObject{{QStringLiteral("id"), id}});
        if (pending) {
            pending->start();
        }
    }

    app::ApplicationShell &shell;
    QObject events;
    std::map<QString, Seat> seats;
    quint64 nextGeneration = 0;
    bool contextReady = false;
};

PluginServices::PluginServices(app::ApplicationShell &shell) : impl_(std::make_unique<Impl>(shell)) {}

PluginServices::~PluginServices()
{
    while (!impl_->seats.empty()) {
        const QString id = impl_->seats.begin()->first;
        detach(id);
    }
}

void PluginServices::attach(const QString &pluginId, const QString &pluginRoot, Emit emitEvent)
{
    auto [entry, inserted] = impl_->seats.try_emplace(pluginId);
    if (inserted) {
        auto &seat = entry->second;
        seat.root = pluginRoot;
        seat.emitEvent = std::move(emitEvent);
        seat.generation = ++impl_->nextGeneration;
    }
}

void PluginServices::activate(const QString &pluginId)
{
    auto *seat = impl_->seatFor(pluginId);
    if (!seat || seat->active) {
        return;
    }
    seat->active = true;
    int order = 110;
    for (const auto &[id, title] : seat->commands) {
        app::CommandSpec command;
        command.id = qualified(pluginId, id);
        command.text = menuTitle(title);
        command.menu = QStringLiteral("project");
        command.order = order++;
        impl_->shell.commands()->add(command);
        impl_->shell.commands()->setHandler(command.id, [this, pluginId, id] {
            impl_->queueEvent(pluginId, QStringLiteral("command.invoked"), {{QStringLiteral("id"), id}});
        });
    }
    for (auto dock = seat->docks.cbegin(); dock != seat->docks.cend(); ++dock) {
        const QString id = dock.key();
        impl_->shell.panels()->addPanel({qualified(pluginId, id), dock->title, pluginId, Qt::RightDockWidgetArea,
                                       [this, pluginId, id]() -> QWidget * {
            const auto *current = impl_->seatFor(pluginId);
            if (!current || !current->active) {
                return nullptr;
            }
            auto *controls = new PluginControls([this, pluginId, id](const QString &controlId, const QJsonValue &value) {
                impl_->queueEvent(pluginId, QStringLiteral("dock.activated"),
                                  {{QStringLiteral("dockId"), id}, {QStringLiteral("controlId"), controlId}, {QStringLiteral("value"), value}});
            });
            controls->setControls(current->docks.value(id).controls);
            return controls;
        }});
        impl_->shell.restoreExtensionPanel(qualified(pluginId, id));
    }
    if (!seat->startupOutput.isEmpty()) {
        app::appendPluginOutput(impl_->shell, seat->startupOutput, seat->previousOutputByte);
        seat->startupOutput.clear();
    }
    if (!seat->commands.isEmpty() || !seat->docks.isEmpty()) {
        impl_->shell.refreshExtensionMenus();
    }
    if (impl_->contextReady) {
        impl_->sendContext(pluginId);
    }
}

void PluginServices::sendInitialContext()
{
    if (impl_->contextReady) {
        return;
    }
    impl_->contextReady = true;
    for (const auto &[pluginId, seat] : impl_->seats) {
        if (seat.active) {
            impl_->sendContext(pluginId);
        }
    }
}

void PluginServices::detach(const QString &pluginId)
{
    auto removed = impl_->seats.extract(pluginId);
    if (removed.empty()) {
        return;
    }
    const auto &seat = removed.mapped();
    if (seat.job) {
        seat.job->abandon();
    }
    if (!seat.active) {
        return;
    }
    for (const auto &command : seat.commands) {
        impl_->shell.commands()->remove(qualified(pluginId, command.first));
    }
    for (auto dock = seat.docks.cbegin(); dock != seat.docks.cend(); ++dock) {
        const QString id = qualified(pluginId, dock.key());
        impl_->shell.commands()->remove(QStringLiteral("view.panel.") + id);
        impl_->shell.panels()->removePanel(id);
    }
}

void PluginServices::dispatch(const QString &pluginId, const QString &method, const QJsonObject &params,
                              Reply reply, Reject reject)
{
    auto *seat = impl_->seatFor(pluginId);
    if (!seat) {
        reject(-32004, QStringLiteral("Plugin services are detached"));
        return;
    }
    const auto operation = wire::operation(method);
    const QString phase = seat->active ? QStringLiteral("active") : QStringLiteral("starting");
    if (operation.value(QStringLiteral("sender")).toString() != QStringLiteral("plugin")) {
        reject(-32601, QStringLiteral("Unknown plugin service"));
        return;
    }
    if (!operation.value(QStringLiteral("phases")).toArray().contains(phase)) {
        reject(-32004, QStringLiteral("Plugin service is unavailable in this phase"));
        return;
    }
    const QString id = params.value(QStringLiteral("id")).toString();
    if (method == QStringLiteral("command.register")) {
        impl_->registerCommand(params, *seat, reply, reject);
    } else if (method == QStringLiteral("dock.create") || method == QStringLiteral("dock.update")) {
        impl_->updateDock(pluginId, params, *seat, method == QStringLiteral("dock.create"), reply, reject);
    } else if (method == QStringLiteral("dock.show")) {
        if (!seat->docks.contains(id)) {
            reject(-32003, QStringLiteral("Dock ID does not belong to this plugin"));
            return;
        }
        impl_->shell.panels()->showPanel(qualified(pluginId, id), &impl_->shell);
        reply(QJsonValue::Null);
    } else if (method == QStringLiteral("output.append")) {
        const auto bytes = params.value(QStringLiteral("text")).toString().toUtf8();
        if (seat->active) {
            app::appendPluginOutput(impl_->shell, bytes, seat->previousOutputByte);
        } else if (seat->startupOutput.size() + bytes.size() > wire::limit(u"startupOutputBytes")) {
            reject(-32005, QStringLiteral("Plugin startup output limit reached"));
            return;
        } else {
            seat->startupOutput.append(bytes);
        }
        reply(QJsonValue::Null);
    } else if (method == QStringLiteral("tool.run")) {
        impl_->runTool(pluginId, params, *seat, reply, reject);
    } else if (method == QStringLiteral("tool.stop")) {
        if (!seat->job || seat->jobId != id) {
            reject(-32003, QStringLiteral("Tool job ID does not belong to this plugin or is no longer running"));
            return;
        }
        seat->job->cancel();
        reply(QJsonValue::Null);
    } else if (!dispatchEditor(impl_->shell, method, params, reply, reject)) {
        reject(-32601, QStringLiteral("Unknown plugin service"));
    }
}

} // namespace vedit::plugins
