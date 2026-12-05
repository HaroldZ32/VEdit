#pragma once

#include "package_manifest.h"
#include "plugin_process.h"

#include <QLibrary>
#include <QObject>
#include <QPointer>
#include <QWidget>

#include <deque>
#include <memory>
#include <optional>

namespace vedit::app {

class ApplicationShell;
class PluginHost;

struct PluginCommand {
    QString id;
    QString label;
};

struct PluginControl {
    QString id;
    uint32_t kind;
    QString text;
    QPointer<QWidget> widget;
};

struct PluginPanel {
    QString id;
    QString title;
    QList<PluginControl> controls;
    bool showOnStart = false;
    std::optional<QPointer<QWidget>> nativeWidget;
};

struct PluginEvent {
    uint32_t kind;
    QByteArray id;
    QByteArray panel;
    QByteArray text;
    QByteArray project;
    QByteArray activeFile;
    int32_t status;
};

class PluginInstance final : public QObject {
public:
    PluginInstance(ApplicationShell &shell, const PluginHost &owner, plugins::PluginManifest manifest);
    ~PluginInstance() override;

    bool load();
    void enqueue(uint32_t kind, const QString &id = {}, const QString &panel = {},
                 const QString &text = {}, int32_t status = 0);

private:
    enum class Phase { Loading, Registering, Active, Stopping };

    static int32_t addCommand(void *context, const char *id, const char *label);
    static int32_t addPanel(void *context, const char *id, const char *title);
    static int32_t addQtPanel(void *context, const char *id, const char *title,
                              VeditPluginQtWidgetFactoryV1 factory, void *userData);
    static int32_t addControl(void *context, const char *panel, const char *id,
                              uint32_t kind, const char *text);
    static int32_t setControlText(void *context, const char *panel, const char *id, const char *text);
    static int32_t showPanel(void *context, const char *panel);
    static int32_t startProcess(void *context, const VeditPluginProcessV1 *request);
    static int32_t stopProcess(void *context);
    static int32_t writeOutput(void *context, const char *text);
    static int32_t visitResources(void *context, const char *key,
                                  VeditPluginResourceVisitorV1 visitor, void *data);

    bool allowsUi() const;
    int32_t invalidRegistration();
    QString qualified(const QString &id) const;
    PluginPanel *findPanel(const QString &id);
    void commit();
    void stop();
    void deliver();
    QWidget *createPanel(PluginPanel &panel);

    ApplicationShell &shell_;
    const PluginHost &owner_;
    plugins::PluginManifest manifest_;
    QLibrary library_;
    VeditHostV1 host_;
    const VeditPluginV1 *api_ = nullptr;
    void *state_ = nullptr;
    Phase phase_ = Phase::Loading;
    bool registrationFailed_ = false;
    bool deliveryScheduled_ = false;
    QList<PluginCommand> commands_;
    QList<PluginPanel> panels_;
    std::unique_ptr<QWidget> stagingRoot_;
    QByteArray startupOutput_;
    char previousOutputByte_ = '\0';
    std::deque<PluginEvent> events_;
    PluginProcess process_;
};

QString activePluginFile(const ApplicationShell &shell);

} // namespace vedit::app
