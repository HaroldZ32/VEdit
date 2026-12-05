#pragma once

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

private:
    ApplicationShell &shell_;
    std::vector<std::unique_ptr<PluginInstance>> plugins_;
    bool observing_ = false;
};

} // namespace vedit::app
