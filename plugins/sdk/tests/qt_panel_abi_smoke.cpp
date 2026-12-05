#include <vedit/plugin_v1.h>

#include <QApplication>
#include <QDockWidget>
#include <QFile>
#include <QTemporaryDir>
#include <QTreeWidget>

#include <dlfcn.h>

#include <cstring>
#include <iostream>
#include <memory>

namespace {

struct Calls {
    bool command = false;
    bool shown = false;
    std::unique_ptr<QWidget> staging;
    std::unique_ptr<QDockWidget> dock;
    QWidget *content = nullptr;
};

int32_t addCommand(void *context, const char *id, const char *)
{
    auto &calls = *static_cast<Calls *>(context);
    calls.command = std::strcmp(id, "show") == 0;
    return calls.command ? VEDIT_PLUGIN_OK : VEDIT_PLUGIN_ERROR;
}

int32_t addQtPanel(void *context, const char *id, const char *, VeditPluginQtWidgetFactoryV1 factory,
                   void *userData)
{
    auto &calls = *static_cast<Calls *>(context);
    if (std::strcmp(id, "tree") != 0 || calls.staging || !factory)
        return VEDIT_PLUGIN_ERROR;
    calls.staging = std::make_unique<QWidget>();
    calls.content = static_cast<QWidget *>(factory(userData, calls.staging.get()));
    return calls.content && calls.content->parentWidget() == calls.staging.get()
        ? VEDIT_PLUGIN_OK : VEDIT_PLUGIN_ERROR;
}

int32_t showPanel(void *context, const char *id)
{
    auto &calls = *static_cast<Calls *>(context);
    if (std::strcmp(id, "tree") != 0 || !calls.dock)
        return VEDIT_PLUGIN_ERROR;
    calls.dock->show();
    calls.shown = calls.dock->isVisible();
    return VEDIT_PLUGIN_OK;
}

bool exerciseTree(const VeditPluginV1 &plugin, void *state, Calls &calls)
{
    auto *tree = qobject_cast<QTreeWidget *>(calls.content);
    if (!calls.command || !tree || tree->objectName() != QStringLiteral("qt-tree-widget") ||
        tree->columnCount() != 2 || tree->topLevelItemCount() != 1)
        return false;
    auto *top = tree->topLevelItem(0);
    if (top->text(0) != QStringLiteral("top") || top->childCount() != 2 ||
        top->child(0)->text(0) != QStringLiteral("u_uart") ||
        top->child(1)->text(0) != QStringLiteral("u_fifo"))
        return false;
    calls.dock = std::make_unique<QDockWidget>(QStringLiteral("Qt6 Hierarchy"));
    calls.dock->setWidget(tree);
    calls.staging.reset();
    const VeditPluginEventV1 event{
        sizeof(VeditPluginEventV1), VEDIT_PLUGIN_EVENT_COMMAND, "show", "", "", "", "", 0,
    };
    plugin.event(state, &event);
    tree->setCurrentItem(top->child(0));
    const auto screenshot = qEnvironmentVariable("VEDIT_QT_TREE_SCREENSHOT");
    if (!screenshot.isEmpty()) {
        calls.dock->resize(640, 320);
        QApplication::processEvents();
        if (!calls.dock->grab().save(screenshot))
            return false;
    }
    return calls.shown && tree->currentItem() == top->child(0);
}

bool check(const char *path, const char *name, const char *mode, const QByteArray &expected,
           bool legacyHost = false, bool nullTail = false)
{
    QTemporaryDir directory;
    if (!directory.isValid())
        return false;
    const QString tracePath = directory.filePath(QStringLiteral("trace"));
    qputenv("VEDIT_QT_TREE_TRACE", QFile::encodeName(tracePath));
    qputenv("VEDIT_QT_TREE_MODE", mode);
    void *library = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (!library) {
        std::cerr << dlerror() << '\n';
        return false;
    }
    const auto query = reinterpret_cast<VeditPluginQueryV1>(dlsym(library, "vedit_plugin_query_v1"));
    const auto *plugin = query ? query() : nullptr;
    const bool valid = plugin && plugin->abi_version == VEDIT_PLUGIN_ABI_V1
        && plugin->struct_size >= sizeof(VeditPluginV1) && plugin->id
        && std::strcmp(plugin->id, "qt-tree") == 0 && plugin->start && plugin->event && plugin->stop;
    Calls calls;
    VeditHostV1 host{};
    host.abi_version = VEDIT_PLUGIN_ABI_V1;
    host.struct_size = legacyHost ? VEDIT_HOST_V1_CORE_SIZE : sizeof(host);
    host.context = &calls;
    host.add_command = addCommand;
    host.show_panel = showPanel;
    host.add_qt_panel = nullTail ? nullptr : addQtPanel;
    void *state = nullptr;
    const bool success = *mode == '\0' && !legacyHost && !nullTail;
    const auto status = valid ? plugin->start(&host, "/plugins/qt-tree", &state) : VEDIT_PLUGIN_ERROR;
    const bool outcome = success ? status == VEDIT_PLUGIN_OK && exerciseTree(*plugin, state, calls)
                                 : status == VEDIT_PLUGIN_ERROR;
    calls.dock.reset();
    calls.staging.reset();
    if (state)
        plugin->stop(state);
    const bool closed = dlclose(library) == 0;

    QFile file(tracePath);
    const QByteArray seen = file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray{};
    const bool passed = valid && outcome && closed && seen == expected;
    std::cout << name << (passed ? " PASS\n" : " FAIL\n") << seen.constData();
    return passed;
}

} // namespace

int main(int argc, char **argv)
{
    QApplication application(argc, argv);
    if (argc != 2) {
        std::cerr << "Usage: qt-panel-abi-smoke QT_TREE_PLUGIN\n";
        return 2;
    }
    const char *path = argv[1];
    const bool success = check(path, "shutdown", "", "factory\nshow\nselect-u_uart\nwidget-destroy\nstop\nunload\n");
    const bool startFail = check(path, "start rollback", "start-fail", "factory\nwidget-destroy\nstop\nunload\n");
    const bool factoryFail = check(path, "null factory rollback", "factory-fail", "factory\nwidget-destroy\nstop\nunload\n");
    const bool legacy = check(path, "legacy host size", "", "unload\n", true);
    const bool absent = check(path, "null Qt service", "", "unload\n", false, true);
    return success && startFail && factoryFail && legacy && absent ? 0 : 1;
}
