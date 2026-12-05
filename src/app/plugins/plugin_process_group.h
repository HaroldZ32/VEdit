#pragma once

class QProcess;

namespace vedit::app {

class PluginProcessGroup final {
public:
    PluginProcessGroup() = default;
    ~PluginProcessGroup();
    PluginProcessGroup(const PluginProcessGroup &) = delete;
    PluginProcessGroup &operator=(const PluginProcessGroup &) = delete;

    bool prepare(QProcess &process, int stdoutFd = -1);
    bool signal();
    bool terminate();
    void release();

private:
    int leader_ = -1;
    int lifeline_ = -1;
};

} // namespace vedit::app
