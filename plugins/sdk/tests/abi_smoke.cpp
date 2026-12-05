#include <vedit/plugin_v1.h>

#include <dlfcn.h>

#include <iostream>
#include <string>
#include <string_view>
#include <vector>

namespace {

struct Calls {
    std::vector<std::string> commands;
    std::vector<std::string> panels;
    std::vector<std::string> controls;
    std::string visible;
    std::string activity;
    std::string output;
};

bool exercise(const VeditPluginV1 &plugin, bool rust)
{
    Calls calls;
    const VeditHostV1 host{
        VEDIT_PLUGIN_ABI_V1, VEDIT_HOST_V1_CORE_SIZE, &calls,
        [](void *context, const char *id, const char *) -> int32_t {
            static_cast<Calls *>(context)->commands.emplace_back(id);
            return VEDIT_PLUGIN_OK;
        },
        [](void *context, const char *id, const char *) -> int32_t {
            static_cast<Calls *>(context)->panels.emplace_back(id);
            return VEDIT_PLUGIN_OK;
        },
        [](void *context, const char *, const char *id, uint32_t, const char *) -> int32_t {
            static_cast<Calls *>(context)->controls.emplace_back(id);
            return VEDIT_PLUGIN_OK;
        },
        [](void *context, const char *, const char *, const char *text) -> int32_t {
            static_cast<Calls *>(context)->activity = text;
            return VEDIT_PLUGIN_OK;
        },
        [](void *context, const char *id) -> int32_t {
            static_cast<Calls *>(context)->visible = id;
            return VEDIT_PLUGIN_OK;
        },
        [](void *, const VeditPluginProcessV1 *) -> int32_t { return VEDIT_PLUGIN_ERROR; },
        [](void *) -> int32_t { return VEDIT_PLUGIN_ERROR; },
        [](void *context, const char *text) -> int32_t {
            static_cast<Calls *>(context)->output += text;
            return VEDIT_PLUGIN_OK;
        },
    };
    void *state = nullptr;
    if (plugin.start(&host, "/plugins/example", &state) != VEDIT_PLUGIN_OK)
        return false;

    VeditPluginEventV1 event{
        sizeof(VeditPluginEventV1), VEDIT_PLUGIN_EVENT_COMMAND, "show", "", "", "/hdl", "", 0,
    };
    plugin.event(state, &event);
    const auto expectedControls = rust ? std::vector<std::string>{"activity", "ack", "note"}
                                       : std::vector<std::string>{"activity"};
    const bool commandOk = calls.commands == std::vector<std::string>{"show"}
        && calls.panels == std::vector<std::string>{"status"} && calls.controls == expectedControls
        && calls.visible == "status"
        && calls.activity == (rust ? "Rust command invoked" : "C++ command invoked");

    bool editorOk = true;
    if (rust) {
        event.kind = VEDIT_PLUGIN_EVENT_CONTROL;
        event.panel_id = "status";
        event.id = "note";
        event.text = "signal α";
        plugin.event(state, &event);
        editorOk = calls.activity == "Rust note: signal α";

        event.kind = VEDIT_PLUGIN_EVENT_ACTIVE_FILE_CHANGED;
        event.id = event.panel_id = event.text = "";
        event.active_file = "/hdl/top.sv";
        plugin.event(state, &event);
        editorOk = editorOk && calls.activity == "Rust active file: /hdl/top.sv";

        event.kind = VEDIT_PLUGIN_EVENT_DOCUMENT_SAVED;
        event.text = "/hdl/top.sv";
        plugin.event(state, &event);
        editorOk = editorOk && calls.activity == "Rust saved file: /hdl/top.sv"
            && calls.output == "Rust command invoked\nRust note: signal α\n"
                               "Rust active file: /hdl/top.sv\nRust saved file: /hdl/top.sv\n";
    }
    plugin.stop(state);
    return commandOk && editorOk;
}

bool check(const char *path, std::string_view id)
{
    void *library = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (!library) {
        std::cerr << path << " " << dlerror() << '\n';
        return false;
    }
    const auto query = reinterpret_cast<VeditPluginQueryV1>(dlsym(library, "vedit_plugin_query_v1"));
    const auto *plugin = query ? query() : nullptr;
    const bool valid = plugin && plugin->abi_version == VEDIT_PLUGIN_ABI_V1
        && plugin->struct_size >= sizeof(VeditPluginV1) && plugin->id && plugin->id == id
        && plugin->start && plugin->event && plugin->stop;
    const bool passed = valid && exercise(*plugin, id == "rust-panel");
    const bool closed = dlclose(library) == 0;
    std::cout << id << (passed && closed ? " PASS\n" : " FAIL\n");
    return passed && closed;
}

} // namespace

int main(int argc, char **argv)
{
    if (argc != 3) {
        std::cerr << "Usage: abi-smoke CPP_PLUGIN RUST_PLUGIN\n";
        return 2;
    }
    const bool cpp = check(argv[1], "cpp-panel");
    const bool rust = check(argv[2], "rust-panel");
    return cpp && rust ? 0 : 1;
}
