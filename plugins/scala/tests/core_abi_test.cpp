#include <vedit/plugin_v1.h>

#include <dlfcn.h>

#include <cstddef>
#include <cstring>
#include <iostream>
#include <memory>
#include <string_view>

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

} // namespace

int main(int argc, char **argv)
{
    if (argc != 2) {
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
    dlclose(module);
    std::cout << "Scala host table original=" << core << " truncated-rejected=" << shortTable
              << " extended=" << extended << '\n';
    return core && shortTable && extended ? 0 : 1;
}
