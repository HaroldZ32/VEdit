#include <vedit/plugin_v1.h>

#include <unistd.h>

#include <array>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <system_error>

namespace {

namespace fs = std::filesystem;

enum class ProjectKind { Unknown, Sbt, ScalaCli };
enum class RunState { Idle, Running, Stopping };

constexpr std::string_view RunCommand = "run";
constexpr std::string_view StopCommand = "stop";
constexpr std::array OfflineEnvironment{"COURSIER_MODE=offline"};

struct ScalaPlugin {
    const VeditHostV1 &host;
    fs::path root;
    RunState run = RunState::Idle;
};

bool regularFile(const fs::path &path)
{
    std::error_code error;
    return fs::is_regular_file(path, error);
}

bool containsScala(const fs::path &root)
{
    constexpr int maxDepth = 3;
    constexpr int entryBudget = 2000;
    std::error_code error;
    fs::recursive_directory_iterator current(root, fs::directory_options::skip_permission_denied,
                                             error);
    const fs::recursive_directory_iterator end;
    for (int remaining = entryBudget; !error && current != end && remaining > 0;
         --remaining, current.increment(error)) {
        const fs::path &path = current->path();
        const std::string name = path.filename().string();
        if (current.depth() >= maxDepth || name.starts_with('.') || name == "target"
            || name == "node_modules") {
            current.disable_recursion_pending();
        }
        std::error_code statusError;
        if (!name.starts_with('.') && path.extension() == ".scala"
            && fs::is_regular_file(current->symlink_status(statusError))) {
            return true;
        }
    }
    return false;
}

ProjectKind projectKind(const fs::path &root)
{
    if (regularFile(root / "build.sbt")) {
        return ProjectKind::Sbt;
    }
    if (regularFile(root / "project.scala") || regularFile(root / "scala-cli.conf")
        || containsScala(root)) {
        return ProjectKind::ScalaCli;
    }
    return ProjectKind::Unknown;
}

void output(const ScalaPlugin &plugin, const char *text)
{
    plugin.host.write_output(plugin.host.context, text);
}

template <std::size_t N>
void startRun(ScalaPlugin &plugin, std::string_view tool, const std::string &project,
              const std::array<const char *, N> &args)
{
    const fs::path program = plugin.root / "bin" / tool;
    if (!regularFile(program) || ::access(program.c_str(), X_OK) != 0) {
        const std::string message = "\n[scala] Cannot run: missing executable " + program.string()
                                    + ". Install the Scala plugin with its offline payload.\n";
        output(plugin, message.c_str());
        return;
    }
    const std::string path = program.string();
    const VeditPluginProcessV1 process{
        sizeof(VeditPluginProcessV1), path.c_str(), project.c_str(), args.data(), args.size(),
        OfflineEnvironment.data(), OfflineEnvironment.size(),
    };
    const std::string message = "\n[scala] Running " + std::string(tool) + " offline.\n";
    output(plugin, message.c_str());
    plugin.run = RunState::Running;
    if (plugin.host.start_process(plugin.host.context, &process) != VEDIT_PLUGIN_OK) {
        plugin.run = RunState::Idle;
        output(plugin, "[scala] The host rejected the run request.\n");
    }
}

void runProject(ScalaPlugin &plugin, const char *projectRoot)
{
    if (plugin.run != RunState::Idle) {
        output(plugin, "\n[scala] A Scala run is already active. Stop it first.\n");
        return;
    }
    std::error_code error;
    if (projectRoot == nullptr || *projectRoot == '\0' || !fs::is_directory(projectRoot, error)) {
        output(plugin, "\n[scala] Open a project folder before running Scala.\n");
        return;
    }
    const std::string project = fs::absolute(projectRoot).string();
    switch (projectKind(project)) {
    case ProjectKind::Sbt:
        startRun(plugin, "sbt", project, std::array{"-Dsbt.offline=true", "run"});
        break;
    case ProjectKind::ScalaCli:
        startRun(plugin, "scala-cli", project,
                 std::array{"run", "--offline", "--server=false", "--jvm", "system",
                            project.c_str()});
        break;
    case ProjectKind::Unknown:
        output(plugin, "\n[scala] No Scala project here. Add build.sbt, project.scala or a Scala source file.\n");
        break;
    }
}

void stopRun(ScalaPlugin &plugin)
{
    switch (plugin.run) {
    case RunState::Idle:
        output(plugin, "\n[scala] No Scala run is active.\n");
        return;
    case RunState::Stopping:
        return;
    case RunState::Running:
        break;
    }
    plugin.run = RunState::Stopping;
    if (plugin.host.stop_process(plugin.host.context) == VEDIT_PLUGIN_OK) {
        output(plugin, "\n[scala] Cancelling the Scala run.\n");
    } else {
        plugin.run = RunState::Running;
        output(plugin, "\n[scala] The host could not cancel the Scala run.\n");
    }
}

void processExited(ScalaPlugin &plugin, int32_t status)
{
    const RunState lastRun = plugin.run;
    plugin.run = RunState::Idle;
    if (status >= 0) {
        const std::string message = "\n[scala] Run exited with code " + std::to_string(status) + ".\n";
        output(plugin, message.c_str());
    } else if (lastRun == RunState::Stopping) {
        output(plugin, "\n[scala] Scala run cancelled.\n");
    } else {
        output(plugin, "\n[scala] Scala run failed to start or terminated unexpectedly.\n");
    }
}

int32_t start(const VeditHostV1 *host, const char *root, void **state) noexcept
{
    if (state == nullptr) {
        return VEDIT_PLUGIN_ERROR;
    }
    *state = nullptr;
    if (host == nullptr || host->abi_version != VEDIT_PLUGIN_ABI_V1
        || host->struct_size < VEDIT_HOST_V1_CORE_SIZE || host->add_command == nullptr
        || host->start_process == nullptr || host->stop_process == nullptr
        || host->write_output == nullptr || root == nullptr || *root == '\0') {
        return VEDIT_PLUGIN_ERROR;
    }
    try {
        auto plugin = std::make_unique<ScalaPlugin>(ScalaPlugin{*host, root});
        if (host->add_command(host->context, RunCommand.data(), "&Run Scala Project") != VEDIT_PLUGIN_OK
            || host->add_command(host->context, StopCommand.data(), "&Stop Scala Run") != VEDIT_PLUGIN_OK) {
            return VEDIT_PLUGIN_ERROR;
        }
        *state = plugin.release();
        return VEDIT_PLUGIN_OK;
    } catch (...) {
        return VEDIT_PLUGIN_ERROR;
    }
}

void event(void *state, const VeditPluginEventV1 *notice) noexcept
{
    if (state == nullptr || notice == nullptr || notice->struct_size < sizeof(VeditPluginEventV1)) {
        return;
    }
    auto &plugin = *static_cast<ScalaPlugin *>(state);
    try {
        if (notice->kind == VEDIT_PLUGIN_EVENT_PROCESS_EXITED) {
            processExited(plugin, notice->status);
        } else if (notice->kind == VEDIT_PLUGIN_EVENT_COMMAND && notice->id != nullptr) {
            if (notice->id == RunCommand) {
                runProject(plugin, notice->project_root);
            } else if (notice->id == StopCommand) {
                stopRun(plugin);
            }
        }
    } catch (...) {
        output(plugin, "\n[scala] Could not prepare the Scala run.\n");
    }
}

void stop(void *state) noexcept
{
    delete static_cast<ScalaPlugin *>(state);
}

constexpr VeditPluginV1 Descriptor{
    VEDIT_PLUGIN_ABI_V1, sizeof(VeditPluginV1), "scala", start, event, stop,
};

} // namespace

extern "C" VEDIT_PLUGIN_EXPORT const VeditPluginV1 *vedit_plugin_query_v1(void)
{
    return &Descriptor;
}
