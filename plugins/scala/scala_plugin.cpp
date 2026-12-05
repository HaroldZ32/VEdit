#include <vedit/plugin_v1.h>

#include "profile.h"

#include <unistd.h>

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <limits>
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
constexpr std::array OfflineEnvironment{"COURSIER_MODE=offline", "VEDIT_SCALA_SBT_PROFILE=",
                                        "VEDIT_SCALA_PROFILE_ROOT=", "VEDIT_SCALA_PROFILE_DESCRIPTOR="};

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

std::vector<vedit::scala::Profile> activeProfiles(const ScalaPlugin &plugin)
{
    std::vector<vedit::scala::Profile> profiles;
#ifdef VEDIT_HOST_V1_RESOURCES_SIZE
    if (plugin.host.struct_size >= VEDIT_HOST_V1_RESOURCES_SIZE
        && plugin.host.visit_resources != nullptr) {
        const auto callback = [](void *data, const char *id, const char *root,
                                 const char *descriptor) noexcept {
            if (id == nullptr || root == nullptr || descriptor == nullptr) {
                return;
            }
            try {
                if (auto profile = vedit::scala::loadProfile(id, root, descriptor)) {
                    auto &matches = *static_cast<std::vector<vedit::scala::Profile> *>(data);
                    matches.push_back(std::move(*profile));
                }
            } catch (...) {
                // A failed provider must not prevent other active profiles from resolving.
            }
        };
        if (plugin.host.visit_resources(plugin.host.context, "scala.profile", callback, &profiles)
            != VEDIT_PLUGIN_OK) {
            profiles.clear();
        }
    }
#else
    (void)plugin;
#endif
    return profiles;
}

std::optional<std::string> requestedProfile(const fs::path &project)
{
    const auto marker = project / ".vedit-scala-profile";
    if (!regularFile(marker)) {
        return {};
    }
    std::ifstream file(marker);
    std::string name(130, '\0');
    file.read(name.data(), static_cast<std::streamsize>(name.size()));
    if (!file.eof()) {
        return std::string{};
    }
    name.resize(static_cast<std::size_t>(file.gcount()));
    if (name.ends_with('\n')) {
        name.pop_back();
    }
    if (name.ends_with('\r')) {
        name.pop_back();
    }
    return name;
}

template <std::size_t N, std::size_t E>
void startRun(ScalaPlugin &plugin, std::string_view tool, const std::string &project,
              const std::array<const char *, N> &args,
              const std::array<const char *, E> &environment)
{
    static_assert(N <= std::numeric_limits<uint32_t>::max());
    static_assert(E <= std::numeric_limits<uint32_t>::max());

    const fs::path program = plugin.root / "bin" / tool;
    if (!regularFile(program) || ::access(program.c_str(), X_OK) != 0) {
        const std::string message = "\n[scala] Cannot run: missing executable " + program.string()
                                    + ". Install the Scala plugin with its offline payload.\n";
        output(plugin, message.c_str());
        return;
    }
    const std::string path = program.string();
    const VeditPluginProcessV1 process{
        sizeof(VeditPluginProcessV1), path.c_str(), project.c_str(), args.data(),
        static_cast<uint32_t>(args.size()), environment.data(),
        static_cast<uint32_t>(environment.size()),
    };
    const std::string message = "\n[scala] Running " + std::string(tool) + " offline.\n";
    output(plugin, message.c_str());
    plugin.run = RunState::Running;
    if (plugin.host.start_process(plugin.host.context, &process) != VEDIT_PLUGIN_OK) {
        plugin.run = RunState::Idle;
        output(plugin, "[scala] The host rejected the run request.\n");
    }
}

void runSbt(ScalaPlugin &plugin, const std::string &project)
{
    constexpr std::array args{"-Dsbt.offline=true", "run"};
    const auto requested = requestedProfile(project);
    if (requested && !vedit::scala::validProfileId(*requested)) {
        output(plugin, "\n[scala] .vedit-scala-profile must contain one provider ID.\n");
        return;
    }
    auto profiles = activeProfiles(plugin);
    const auto literals = requested || profiles.empty() ? std::set<std::string>{}
        : vedit::scala::sbtStrings(fs::path(project) / "build.sbt");
    std::erase_if(profiles, [&](const vedit::scala::Profile &profile) {
        if (requested) {
            return profile.id != *requested;
        }
        return profile.markers.empty() || !std::ranges::all_of(profile.markers, [&](const auto &marker) {
            return literals.contains(marker);
        });
    });
    if (profiles.empty()) {
        if (requested) {
            const auto message = "\n[scala] No valid active profile for " + *requested + ". Check its VEdit plugin installation.\n";
            output(plugin, message.c_str());
            return;
        }
        startRun(plugin, "sbt", project, args, OfflineEnvironment);
        return;
    }
    if (profiles.size() > 1) {
        std::ranges::sort(profiles, {}, &vedit::scala::Profile::id);
        std::string message = "\n[scala] Multiple offline profiles match:";
        for (const auto &profile : profiles) {
            message += " " + profile.id;
        }
        message += ". Select one in .vedit-scala-profile.\n";
        output(plugin, message.c_str());
        return;
    }
    const auto &profile = profiles.front();
    const auto idEnv = "VEDIT_SCALA_SBT_PROFILE=" + profile.id;
    const auto rootEnv = "VEDIT_SCALA_PROFILE_ROOT=" + profile.root.native();
    const auto descriptorEnv = "VEDIT_SCALA_PROFILE_DESCRIPTOR=" + profile.descriptor.native();
    const std::array environment{OfflineEnvironment[0], idEnv.c_str(), rootEnv.c_str(), descriptorEnv.c_str()};
    const auto message = "\n[scala] Using offline profile " + profile.id + ".\n";
    output(plugin, message.c_str());
    startRun(plugin, "sbt", project, args, environment);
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
        runSbt(plugin, project);
        break;
    case ProjectKind::ScalaCli:
        startRun(plugin, "scala-cli", project,
                 std::array{"run", "--offline", "--server=false", "--jvm", "system",
                            project.c_str()}, OfflineEnvironment);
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
