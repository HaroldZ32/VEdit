#include <vedit/plugin_v1.h>

#include <cstdio>
#include <cstring>
#include <memory>
#include <string>

namespace {

struct State {
    const VeditHostV1 *host;
    std::string root;
};

const char *panel = "status";
const char *activity = "activity";

void marker(const State &state, const char *name)
{
    if (FILE *file = std::fopen((state.root + '/' + name).c_str(), "w")) {
        std::fclose(file);
    }
}

bool hasFile(const State &state, const char *name)
{
    if (FILE *file = std::fopen((state.root + '/' + name).c_str(), "r")) {
        std::fclose(file);
        return true;
    }
    return false;
}

void visitResource(void *data, const char *id, const char *root, const char *resource)
{
    const auto &state = *static_cast<const State *>(data);
    if (std::string(resource) == std::string(root) + "/profile.json") {
        marker(state, (std::string("resource-") + id).c_str());
    } else if (std::string(resource) == std::string(root) + "/palette.txt") {
        marker(state, (std::string("palette-") + id).c_str());
    }
}

int32_t start(const VeditHostV1 *host, const char *root, void **out)
{
    auto state = std::make_unique<State>(State{host, root});
    marker(*state, "started");
    const auto ctx = host->context;
    if (host->add_command(ctx, "show", "Show " VEDIT_TEST_PLUGIN_ID) ||
        host->add_command(ctx, "run", "Run " VEDIT_TEST_PLUGIN_ID) ||
        host->add_command(ctx, "wrapper", "Run short wrapper " VEDIT_TEST_PLUGIN_ID) ||
        host->add_command(ctx, "hold-child", "Hold child " VEDIT_TEST_PLUGIN_ID) ||
        host->add_command(ctx, "stop-child", "Stop child " VEDIT_TEST_PLUGIN_ID) ||
        host->add_command(ctx, "cancel", "Cancel " VEDIT_TEST_PLUGIN_ID) ||
        host->add_command(ctx, "resources", "Visit resources " VEDIT_TEST_PLUGIN_ID) ||
        host->add_panel(ctx, panel, "Plugin " VEDIT_TEST_PLUGIN_ID) ||
        host->add_control(ctx, panel, "label", VEDIT_PLUGIN_CONTROL_LABEL, "Send a note") ||
        host->add_control(ctx, panel, "note", VEDIT_PLUGIN_CONTROL_INPUT, "") ||
        host->add_control(ctx, panel, "ack", VEDIT_PLUGIN_CONTROL_BUTTON, "Acknowledge") ||
        host->add_control(ctx, panel, activity, VEDIT_PLUGIN_CONTROL_TEXT, "Ready")) {
        return VEDIT_PLUGIN_ERROR;
    }
    if (hasFile(*state, "reject")) {
        host->show_panel(ctx, panel);
        host->write_output(ctx, "REJECTED_OUTPUT\n");
        host->add_command(ctx, "show", "Duplicate registration");
    }
    *out = state.release();
    return VEDIT_PLUGIN_OK;
}

void event(void *raw, const VeditPluginEventV1 *event)
{
    const auto &state = *static_cast<State *>(raw);
    const auto *host = state.host;
    const auto ctx = host->context;
    std::string message;
    switch (event->kind) {
    case VEDIT_PLUGIN_EVENT_COMMAND:
        if (std::strcmp(event->id, "show") == 0) {
            host->show_panel(ctx, panel);
            message = std::string(VEDIT_TEST_PLUGIN_ID) + " command";
        } else if (std::strcmp(event->id, "run") == 0) {
            const char *args[]{"-c", "test \"$PWD\" = \"$2\" && test \"$VEDIT_PLUGIN_FIXTURE\" = present || exit 9; "
                                     "printf '%s\\n' \"$1\"; printf 'fixture stderr\\n' >&2",
                               "vedit-plugin-fixture", "plugin child ; $literal", state.root.c_str()};
            const char *env[]{"VEDIT_PLUGIN_FIXTURE=present"};
            const VeditPluginProcessV1 process{sizeof(process), "/bin/sh", state.root.c_str(),
                                              args, 5, env, 1};
            host->start_process(ctx, &process);
            message = "Process requested";
        } else if (std::strcmp(event->id, "wrapper") == 0 || std::strcmp(event->id, "hold-child") == 0) {
            const bool shortWrapper = std::strcmp(event->id, "wrapper") == 0;
            const char *args[]{"-c",
                "/usr/bin/sleep 12 & child=$!; printf '%s\\n' \"$child\" > \"$1\"; "
                "if test \"$2\" = short; then printf 'wrapper exited\\n'; exit 19; fi; wait \"$child\"",
                "vedit-plugin-fixture", shortWrapper ? "short-child.pid" : "held-child.pid",
                shortWrapper ? "short" : "hold"};
            const VeditPluginProcessV1 process{sizeof(process), "/bin/sh", state.root.c_str(),
                                              args, 5, nullptr, 0};
            host->start_process(ctx, &process);
            message = "Descendant requested";
        } else if (std::strcmp(event->id, "stop-child") == 0) {
            host->stop_process(ctx);
            message = "Cancellation requested";
        } else if (std::strcmp(event->id, "resources") == 0 &&
                   host->struct_size >= VEDIT_HOST_V1_RESOURCES_SIZE && host->visit_resources) {
            host->visit_resources(ctx, "scala.profile", visitResource, raw);
            host->visit_resources(ctx, "editor.palette", visitResource, raw);
        } else if (std::strcmp(event->id, "cancel") == 0) {
            const char *args[]{"15"};
            const VeditPluginProcessV1 process{sizeof(process), "/usr/bin/sleep", state.root.c_str(),
                                              args, 1, nullptr, 0};
            host->start_process(ctx, &process);
            host->stop_process(ctx);
            message = "Cancellation requested";
        }
        break;
    case VEDIT_PLUGIN_EVENT_CONTROL:
        if (std::strcmp(event->panel_id, panel) == 0) {
            message = std::strcmp(event->id, "ack") == 0 ? "Acknowledged"
                                                          : std::string("Note ") + event->text;
        }
        break;
    case VEDIT_PLUGIN_EVENT_PROJECT_CHANGED:
        message = std::string("Project ") + event->project_root;
        break;
    case VEDIT_PLUGIN_EVENT_ACTIVE_FILE_CHANGED:
        message = std::string("Active ") + event->active_file;
        break;
    case VEDIT_PLUGIN_EVENT_DOCUMENT_SAVED:
        message = std::string("Saved ") + event->text;
        break;
    case VEDIT_PLUGIN_EVENT_PROCESS_EXITED:
        message = "Exit " + std::to_string(event->status);
        break;
    }
    if (!message.empty()) {
        host->set_control_text(ctx, panel, activity, message.c_str());
    }
}

void stop(void *raw)
{
    std::unique_ptr<State> state(static_cast<State *>(raw));
    marker(*state, "stopped");
}

} // namespace

extern "C" VEDIT_PLUGIN_EXPORT const VeditPluginV1 *vedit_plugin_query_v1(void)
{
    static const VeditPluginV1 api{VEDIT_TEST_PLUGIN_ABI, sizeof(VeditPluginV1),
                                  VEDIT_TEST_PLUGIN_ID, start, event, stop};
    return &api;
}
