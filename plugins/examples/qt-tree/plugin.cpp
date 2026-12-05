#include <vedit/plugin_v1.h>

#include <QPointer>
#include <QTreeWidget>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

namespace {

void trace(const char *marker)
{
    const char *path = std::getenv("VEDIT_QT_TREE_TRACE");
    if (path && *path) {
        if (auto *file = std::fopen(path, "a")) {
            std::fputs(marker, file);
            std::fputc('\n', file);
            std::fclose(file);
        }
    }
}

bool modeIs(const char *expected)
{
    const char *mode = std::getenv("VEDIT_QT_TREE_MODE");
    return mode && std::strcmp(mode, expected) == 0;
}

class HierarchyTree final : public QTreeWidget {
public:
    explicit HierarchyTree(QWidget *parent) : QTreeWidget(parent)
    {
        setObjectName(QStringLiteral("qt-tree-widget"));
        setHeaderLabels({QStringLiteral("Instance"), QStringLiteral("Module")});
        auto *top = new QTreeWidgetItem(this, {QStringLiteral("top"), QStringLiteral("SoC")});
        new QTreeWidgetItem(top, {QStringLiteral("u_uart"), QStringLiteral("Uart")});
        new QTreeWidgetItem(top, {QStringLiteral("u_fifo"), QStringLiteral("Fifo")});
        expandAll();
        connect(this, &QTreeWidget::currentItemChanged, this, [](QTreeWidgetItem *current) {
            if (current && current->text(0) == QStringLiteral("u_uart"))
                trace("select-u_uart");
        });
    }

    ~HierarchyTree() override { trace("widget-destroy"); }
};

struct State {
    const VeditHostV1 *host;
    QPointer<HierarchyTree> widget;
};

void *createTree(void *userData, void *parentWidget) noexcept
{
    trace("factory");
    auto *state = static_cast<State *>(userData);
    try {
        auto *tree = new HierarchyTree(static_cast<QWidget *>(parentWidget));
        state->widget = tree;
        // A null return deliberately leaves the new child to the staging parent in this test case.
        return modeIs("factory-fail") ? nullptr : static_cast<QWidget *>(tree);
    } catch (...) {
        return nullptr;
    }
}

int32_t start(const VeditHostV1 *host, const char *, void **state)
{
    *state = nullptr;
    if (!host || host->abi_version != VEDIT_PLUGIN_ABI_V1 ||
        host->struct_size < VEDIT_HOST_V1_QT_PANEL_SIZE || !host->add_qt_panel)
        return VEDIT_PLUGIN_ERROR;

    auto *instance = new (std::nothrow) State{host, nullptr};
    if (!instance)
        return VEDIT_PLUGIN_ERROR;
    *state = instance;
    if (host->add_command(host->context, "show", "Show Qt Hierarchy") != VEDIT_PLUGIN_OK ||
        host->add_qt_panel(host->context, "tree", "Qt6 Hierarchy", createTree, instance) != VEDIT_PLUGIN_OK ||
        modeIs("start-fail"))
        return VEDIT_PLUGIN_ERROR;

    return VEDIT_PLUGIN_OK;
}

void event(void *state, const VeditPluginEventV1 *event)
{
    if (event->struct_size < sizeof(*event) || event->kind != VEDIT_PLUGIN_EVENT_COMMAND ||
        std::strcmp(event->id, "show") != 0)
        return;

    const auto *host = static_cast<State *>(state)->host;
    host->show_panel(host->context, "tree");
    trace("show");
}

void stop(void *state)
{
    auto *instance = static_cast<State *>(state);
    trace(instance->widget ? "stop-widget-still-live" : "stop");
    delete instance;
}

#if defined(__GNUC__) && defined(__linux__)
__attribute__((destructor)) void unload() { trace("unload"); }
#endif

const VeditPluginV1 descriptor{
    VEDIT_PLUGIN_ABI_V1, sizeof(VeditPluginV1), "qt-tree", start, event, stop,
};

} // namespace

extern "C" VEDIT_PLUGIN_EXPORT const VeditPluginV1 *vedit_plugin_query_v1(void)
{
    return &descriptor;
}
