#include <vedit/plugin_v1.h>

#include <cstring>

namespace {

int32_t start(const VeditHostV1 *host, const char *, void **state)
{
    *state = nullptr;
    if (!host || host->abi_version != VEDIT_PLUGIN_ABI_V1 || host->struct_size < VEDIT_HOST_V1_CORE_SIZE)
        return VEDIT_PLUGIN_ERROR;
    if (host->add_command(host->context, "show", "Show C++ Panel") != VEDIT_PLUGIN_OK ||
        host->add_panel(host->context, "status", "C++ Plugin") != VEDIT_PLUGIN_OK ||
        host->add_control(host->context, "status", "activity", VEDIT_PLUGIN_CONTROL_TEXT,
                          "C++ plugin ready") != VEDIT_PLUGIN_OK)
        return VEDIT_PLUGIN_ERROR;

    *state = const_cast<VeditHostV1 *>(host);
    return VEDIT_PLUGIN_OK;
}

void writeResource(void *data, const char *id, const char *root, const char *path)
{
    const auto *host = static_cast<const VeditHostV1 *>(data);
    const char *fields[]{id, root, path};
    for (const auto *field : fields) {
        host->write_output(host->context, field);
        host->write_output(host->context, "\n");
    }
}

void event(void *state, const VeditPluginEventV1 *event)
{
    if (event->struct_size < sizeof(*event) || event->kind != VEDIT_PLUGIN_EVENT_COMMAND ||
        std::strcmp(event->id, "show") != 0)
        return;

    const auto *host = static_cast<const VeditHostV1 *>(state);
    host->show_panel(host->context, "status");
    host->set_control_text(host->context, "status", "activity", "C++ command invoked");
    if (host->struct_size >= VEDIT_HOST_V1_RESOURCES_SIZE && host->visit_resources && host->write_output) {
        host->visit_resources(host->context, "panel.help", writeResource, state);
    }
}

void stop(void *) {}

const VeditPluginV1 descriptor{
    VEDIT_PLUGIN_ABI_V1, sizeof(VeditPluginV1), "cpp-panel", start, event, stop,
};

} // namespace

extern "C" VEDIT_PLUGIN_EXPORT const VeditPluginV1 *vedit_plugin_query_v1(void)
{
    return &descriptor;
}
