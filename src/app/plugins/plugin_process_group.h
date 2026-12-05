#pragma once

class QProcess;

namespace vedit::app {

class PluginProcessGroup final {
public:
    PluginProcessGroup() = default;
    ~PluginProcessGroup();
    PluginProcessGroup(const PluginProcessGroup &) = delete;
    PluginProcessGroup &operator=(const PluginProcessGroup &) = delete;

    bool prepare(QProcess &process);
    bool signal();
    void release();

private:
    int leader_ = -1;
    int lifeline_ = -1;
};

} // namespace vedit::app
