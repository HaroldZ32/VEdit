#pragma once

#include "plugin_process_group.h"

#include <vedit/plugin_v1.h>

#include <QProcess>

#include <functional>

namespace vedit::app {

class ApplicationShell;

class PluginProcess final {
public:
    using Output = std::function<void(const QByteArray &)>;
    using Exited = std::function<void(int32_t)>;

    PluginProcess(Output output, Exited exited);
    int32_t start(const VeditPluginProcessV1 *request);
    int32_t cancel();
    void shutdown();

private:
    void finish(int32_t status);
    void killGroup();

    QProcess process_;
    PluginProcessGroup group_;
    Output output_;
    Exited exited_;
    bool running_ = false;
    bool cancelled_ = false;
};

void appendPluginOutput(ApplicationShell &shell, const QByteArray &bytes, char &previousByte);

} // namespace vedit::app
