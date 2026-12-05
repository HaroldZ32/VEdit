#include <vedit/plugin_v1.h>

#include <dlfcn.h>

#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace {

struct HostCalls {
    int commands = 0;
    int output = 0;
};

int32_t addCommand(void *context, const char *id, const char *)
{
    auto &calls = *static_cast<HostCalls *>(context);
    const std::string_view expected = calls.commands == 0 ? "run" : "stop";
    if (++calls.commands > 2 || id != expected) {
        return VEDIT_PLUGIN_ERROR;
    }
    return VEDIT_PLUGIN_OK;
}

int32_t writeOutput(void *context, const char *)
{
    ++static_cast<HostCalls *>(context)->output;
    return VEDIT_PLUGIN_OK;
}

bool tryStart(const VeditPluginV1 &plugin, uint32_t size, bool supported)
{
    HostCalls calls;
    VeditHostV1 table{};
    table.abi_version = VEDIT_PLUGIN_ABI_V1;
    table.struct_size = size;
    table.context = &calls;
    table.add_command = addCommand;
    table.start_process = [](void *, const VeditPluginProcessV1 *) -> int32_t {
        return VEDIT_PLUGIN_ERROR;
    };
    table.stop_process = [](void *) -> int32_t { return VEDIT_PLUGIN_ERROR; };
    table.write_output = writeOutput;

    auto prefix = std::make_unique_for_overwrite<std::byte[]>(size);
    std::memcpy(prefix.get(), &table, size);
    void *state = nullptr;
    const auto status = plugin.start(reinterpret_cast<const VeditHostV1 *>(prefix.get()),
                                     ".", &state);
    const bool started = status == VEDIT_PLUGIN_OK && state != nullptr;
    if (started) {
        const VeditPluginEventV1 stopCommand{
            sizeof(VeditPluginEventV1), VEDIT_PLUGIN_EVENT_COMMAND, "stop", "", "", "", "", 0,
        };
        plugin.event(state, &stopCommand);
    }
    if (state != nullptr) {
        plugin.stop(state);
    }
    if (supported) {
        return started && calls.commands == 2 && calls.output == 1;
    }
    return status == VEDIT_PLUGIN_ERROR && state == nullptr && calls.commands == 0
           && calls.output == 0;
}

#ifdef VEDIT_HOST_V1_RESOURCES_SIZE
namespace fs = std::filesystem;

struct Provider {
    std::string id;
    fs::path root;
    fs::path descriptor;
};

struct ProfileCalls {
    std::vector<Provider> providers;
    std::string selected;
    std::string output;
    int launches = 0;
};

void dispatch(const VeditPluginV1 &plugin, void *state, const std::string &project)
{
    const VeditPluginEventV1 run{sizeof(VeditPluginEventV1), VEDIT_PLUGIN_EVENT_COMMAND,
                                 "run", "", "", project.c_str(), "", 0};
    plugin.event(state, &run);
}

bool tryProfiles(const VeditPluginV1 &plugin, const fs::path &fixtures, const fs::path &installed)
{
    std::string temp = (fs::temp_directory_path() / "vedit-scala-abi.XXXXXX").string();
    if (mkdtemp(temp.data()) == nullptr) {
        return false;
    }
    const fs::path root = temp;
    fs::create_directory(root / "bin");
    std::ofstream(root / "bin/sbt") << "#!/bin/sh\n";
    fs::permissions(root / "bin/sbt", fs::perms::owner_exec, fs::perm_options::add);

    ProfileCalls calls;
    VeditHostV1 table{};
    table.abi_version = VEDIT_PLUGIN_ABI_V1;
    table.struct_size = VEDIT_HOST_V1_RESOURCES_SIZE;
    table.context = &calls;
    table.add_command = [](void *, const char *, const char *) -> int32_t { return VEDIT_PLUGIN_OK; };
    table.write_output = [](void *context, const char *text) -> int32_t {
        static_cast<ProfileCalls *>(context)->output += text;
        return VEDIT_PLUGIN_OK;
    };
    table.stop_process = [](void *) -> int32_t { return VEDIT_PLUGIN_OK; };
    table.visit_resources = [](void *context, const char *key, VeditPluginResourceVisitorV1 visit,
                               void *data) -> int32_t {
        if (std::string_view(key) != "scala.profile") {
            return VEDIT_PLUGIN_ERROR;
        }
        for (const auto &provider : static_cast<ProfileCalls *>(context)->providers) {
            visit(data, provider.id.c_str(), provider.root.c_str(), provider.descriptor.c_str());
        }
        return VEDIT_PLUGIN_OK;
    };
    table.start_process = [](void *context, const VeditPluginProcessV1 *process) -> int32_t {
        auto &call = *static_cast<ProfileCalls *>(context);
        call.selected.clear();
        for (unsigned i = 0; i < process->environment_count; ++i) {
            const std::string_view env = process->environment[i];
            constexpr std::string_view prefix = "VEDIT_SCALA_SBT_PROFILE=";
            if (env.starts_with(prefix)) {
                call.selected = env.substr(prefix.size());
            }
        }
        ++call.launches;
        return VEDIT_PLUGIN_OK;
    };

    const Provider neutral{"neutral-hdl", fixtures / "neutral-hdl",
                           fixtures / "neutral-hdl/metadata/lang-profile.json"};
    const auto run = [&](std::string_view source, std::string_view expected) {
        std::ofstream(root / "build.sbt") << source;
        calls.launches = 0;
        calls.output.clear();
        void *state = nullptr;
        if (plugin.start(&table, temp.c_str(), &state) != VEDIT_PLUGIN_OK) {
            return false;
        }
        dispatch(plugin, state, temp);
        plugin.stop(state);
        return calls.launches == 1 && calls.selected == expected;
    };
    const auto refusal = [&](std::string_view source, std::string_view diagnostic) {
        run(source, "");
        return calls.launches == 0 && calls.output.find(diagnostic) != std::string::npos;
    };
    constexpr std::string_view neutralProject =
        "libraryDependencies += \"org.example.neutral\" %% \"neutral-core\" % \"1.0.0\"";
    const bool base = run(neutralProject, "");
    calls.providers = {neutral};
    const bool thirdParty = run(neutralProject, "neutral-hdl");
    const bool ignoredComment = run("/* outer /* nested */ \"org.example.neutral\" \"neutral-core\" */", "");
    calls.providers = {{neutral.id, root, neutral.descriptor}};
    const bool contained = run(neutralProject, "");
    std::ofstream(root / ".vedit-scala-profile") << "neutral-hdl\n";
    const bool missing = refusal(neutralProject, "No valid active profile for neutral-hdl");
    calls.providers = {neutral};
    const bool explicitSelection = run("name := \"unrelated\"", "neutral-hdl");
    fs::remove(root / ".vedit-scala-profile");

    bool installedProfiles = true;
    if (!installed.empty()) {
        calls.providers = {neutral, {"spinalhdl", installed / "spinalhdl", installed / "spinalhdl/profile.json"},
                           {"chisel", installed / "chisel", installed / "chisel/profile.json"}};
        const bool spinal = run("libraryDependencies += \"com.github.spinalhdl\" %% \"spinalhdl-core\"", "spinalhdl");
        const bool chisel = run("libraryDependencies += \"org.chipsalliance\" %% \"chisel\"", "chisel");
        const bool ambiguous = refusal("\"com.github.spinalhdl\" \"org.chipsalliance\" \"chisel\"",
                                       "Multiple offline profiles match: chisel spinalhdl.");
        installedProfiles = spinal && chisel && ambiguous;
        std::cout << "Installed dispatch spinalhdl=" << spinal << " chisel=" << chisel
                  << " sorted-ambiguity=" << ambiguous << '\n';
    }
    fs::remove_all(root);
    std::cout << "Scala profiles base=" << base << " neutral=" << thirdParty << " comments=" << ignoredComment
              << " contained=" << contained << " missing=" << missing << " explicit=" << explicitSelection << '\n';
    return base && thirdParty && ignoredComment && contained && missing && explicitSelection && installedProfiles;
}
#endif

} // namespace

int main(int argc, char **argv)
{
    if (argc < 2 || argc > 4) {
        return 1;
    }
    void *module = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    if (module == nullptr) {
        std::cerr << dlerror() << '\n';
        return 1;
    }
    const auto query = reinterpret_cast<VeditPluginQueryV1>(dlsym(module, "vedit_plugin_query_v1"));
    const VeditPluginV1 *plugin = query == nullptr ? nullptr : query();
    if (plugin == nullptr || plugin->abi_version != VEDIT_PLUGIN_ABI_V1
        || plugin->struct_size < sizeof(VeditPluginV1)) {
        dlclose(module);
        return 1;
    }
    const bool core = tryStart(*plugin, VEDIT_HOST_V1_CORE_SIZE, true);
    const bool shortTable = tryStart(*plugin, VEDIT_HOST_V1_CORE_SIZE - 1, false);
    const bool extended = tryStart(*plugin, sizeof(VeditHostV1), true);
#ifdef VEDIT_HOST_V1_RESOURCES_SIZE
    const bool profiles = argc == 2 || tryProfiles(*plugin, argv[2], argc == 4 ? argv[3] : "");
#else
    const bool profiles = true;
#endif
    dlclose(module);
    std::cout << "Scala host table original=" << core << " truncated-rejected=" << shortTable
              << " extended=" << extended << '\n';
    return core && shortTable && extended && profiles ? 0 : 1;
}
