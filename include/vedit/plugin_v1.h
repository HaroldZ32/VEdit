#ifndef VEDIT_PLUGIN_V1_H
#define VEDIT_PLUGIN_V1_H

#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32)
#define VEDIT_PLUGIN_EXPORT __declspec(dllexport)
#elif defined(__GNUC__)
#define VEDIT_PLUGIN_EXPORT __attribute__((visibility("default")))
#else
#define VEDIT_PLUGIN_EXPORT
#endif

#ifdef __cplusplus
extern "C" {
#endif

enum {
    VEDIT_PLUGIN_ABI_V1 = 1,
    VEDIT_PLUGIN_OK = 0,
    VEDIT_PLUGIN_ERROR = -1,
};

enum {
    VEDIT_PLUGIN_CONTROL_LABEL = 1,
    VEDIT_PLUGIN_CONTROL_BUTTON = 2,
    VEDIT_PLUGIN_CONTROL_INPUT = 3,
    VEDIT_PLUGIN_CONTROL_TEXT = 4,
};

enum {
    VEDIT_PLUGIN_EVENT_COMMAND = 1,
    VEDIT_PLUGIN_EVENT_CONTROL = 2,
    VEDIT_PLUGIN_EVENT_PROJECT_CHANGED = 3,
    VEDIT_PLUGIN_EVENT_ACTIVE_FILE_CHANGED = 4,
    VEDIT_PLUGIN_EVENT_DOCUMENT_SAVED = 5,
    VEDIT_PLUGIN_EVENT_PROCESS_EXITED = 6,
};

typedef struct VeditPluginProcessV1 {
    uint32_t struct_size;
    const char *program;
    const char *working_directory;
    const char *const *argv;
    uint32_t argc;
    const char *const *environment;
    uint32_t environment_count;
} VeditPluginProcessV1;

typedef struct VeditPluginEventV1 {
    uint32_t struct_size;
    uint32_t kind;
    const char *id;
    const char *panel_id;
    const char *text;
    const char *project_root;
    const char *active_file;
    int32_t status;
} VeditPluginEventV1;

typedef void *(*VeditPluginQtWidgetFactoryV1)(void *user_data, void *parent_widget);
typedef int32_t (*VeditHostAddQtPanelV1)(void *context, const char *id, const char *title,
                                       VeditPluginQtWidgetFactoryV1 factory, void *user_data);

typedef void (*VeditPluginResourceVisitorV1)(void *user_data, const char *id,
                                             const char *plugin_root, const char *resource_path);
typedef int32_t (*VeditHostVisitResourcesV1)(void *context, const char *key,
                                             VeditPluginResourceVisitorV1 visitor, void *user_data);

typedef struct VeditHostV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    void *context;
    int32_t (*add_command)(void *context, const char *id, const char *label);
    int32_t (*add_panel)(void *context, const char *id, const char *title);
    int32_t (*add_control)(void *context, const char *panel_id, const char *id,
                           uint32_t kind, const char *text);
    int32_t (*set_control_text)(void *context, const char *panel_id, const char *id,
                                const char *text);
    int32_t (*show_panel)(void *context, const char *panel_id);
    int32_t (*start_process)(void *context, const VeditPluginProcessV1 *process);
    int32_t (*stop_process)(void *context);
    int32_t (*write_output)(void *context, const char *text);
#ifdef __cplusplus
    VeditHostAddQtPanelV1 add_qt_panel = nullptr;
    VeditHostVisitResourcesV1 visit_resources = nullptr;
#else
    VeditHostAddQtPanelV1 add_qt_panel;
    VeditHostVisitResourcesV1 visit_resources;
#endif
} VeditHostV1;

#define VEDIT_HOST_V1_CORE_SIZE offsetof(VeditHostV1, add_qt_panel)
#define VEDIT_HOST_V1_QT_PANEL_SIZE (VEDIT_HOST_V1_CORE_SIZE + sizeof(VeditHostAddQtPanelV1))
#define VEDIT_HOST_V1_RESOURCES_SIZE (offsetof(VeditHostV1, visit_resources) + sizeof(VeditHostVisitResourcesV1))

typedef struct VeditPluginV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    const char *id;
    int32_t (*start)(const VeditHostV1 *host, const char *plugin_root, void **state);
    void (*event)(void *state, const VeditPluginEventV1 *event);
    void (*stop)(void *state);
} VeditPluginV1;

typedef const VeditPluginV1 *(*VeditPluginQueryV1)(void);
VEDIT_PLUGIN_EXPORT const VeditPluginV1 *vedit_plugin_query_v1(void);

#ifdef __cplusplus
}
#endif

#endif
