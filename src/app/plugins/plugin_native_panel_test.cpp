#include "app_shell.h"
#include "command_registry.h"
#include "kernel/ktexteditor_provider.h"
#include "panel_registry.h"
#include "plugin_host.h"
#include "runtime_init.h"

#include <QAction>
#include <QApplication>
#include <QDir>
#include <QDockWidget>
#include <QFile>
#include <QMenu>
#include <QMenuBar>
#include <QPointer>
#include <QTemporaryDir>
#include <QTest>
#include <QTreeWidget>

#include <cstdio>

namespace {
using namespace vedit::app;

const QString kPanel = QStringLiteral("plugin.qt-tree.tree");
const QString kCommand = QStringLiteral("plugin.qt-tree.show");
const QString kToggle = QStringLiteral("view.panel.plugin.qt-tree.tree");
int failures = 0;

void check(const char *name, bool ok)
{
    std::printf("QT-PANEL %s %s\n", ok ? "PASS" : "FAIL", name);
    failures += !ok;
}

bool put(const QString &path, const QByteArray &bytes)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
}

QByteArray load(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

void exerciseTree(ApplicationShell &shell, QPointer<QTreeWidget> &tree)
{
    auto *toggle = shell.commands()->action(kToggle);
    bool listed = false;
    for (const auto *topLevel : shell.menuBar()->actions()) {
        const auto *menu = topLevel->menu();
        if (menu && menu->objectName() == QStringLiteral("menu-view")) {
            listed = toggle && menu->actions().contains(toggle);
            break;
        }
    }
    check("native dock listed in View menu", listed);
    if (!listed) {
        return;
    }
    toggle->trigger();
    QApplication::processEvents();
    auto *dock = shell.panels()->dock(kPanel);
    tree = dock ? qobject_cast<QTreeWidget *>(dock->widget()) : nullptr;
    check("View opens the visible plugin-owned tree", tree && tree->isVisible() &&
        tree->objectName() == QStringLiteral("qt-tree-widget") && tree->columnCount() == 2);
    if (!tree) {
        return;
    }
    auto *top = tree->topLevelItem(0);
    auto *uart = top ? top->child(0) : nullptr;
    check("native widget provides hierarchy data", top && uart && top->childCount() == 2 &&
        uart->text(0) == QStringLiteral("u_uart") && uart->text(1) == QStringLiteral("Uart"));
    if (uart) {
        tree->setCurrentItem(top);
        tree->setFocus();
        QTest::keyClick(tree, Qt::Key_Left);
        check("tree collapses with the keyboard", !top->isExpanded());
        QTest::keyClick(tree, Qt::Key_Right);
        check("tree expands with the keyboard", top->isExpanded());
        QTest::mouseClick(tree->viewport(), Qt::LeftButton, Qt::NoModifier,
                          tree->visualItemRect(uart).center());
        check("click selects a native tree row", tree->currentItem() == uart);
    }
    dock->close();
    auto *command = shell.commands()->action(kCommand);
    if (command) {
        command->trigger();
    }
    QApplication::processEvents();
    check("plugin command reopens the same native tree", tree && tree->isVisible() && dock->widget() == tree);
    if (qEnvironmentVariableIsSet("VEDIT_QT_PANEL_CAPTURE")) {
        check("captured visible native dock", shell.grab().save(qEnvironmentVariable("VEDIT_QT_PANEL_CAPTURE")));
    }
}

void runCase(const QString &scratch, const QString &library, const char *name,
             const QByteArray &mode, bool interact)
{
    std::printf("QT-PANEL CASE %s\n", name);
    const QString root = QDir(scratch).filePath(QString::fromLatin1(name));
    const QString plugin = root + QStringLiteral("/qt-tree");
    const QString trace = root + QStringLiteral("/trace.log");
    qputenv("VEDIT_QT_TREE_TRACE", trace.toUtf8());
    qputenv("VEDIT_QT_TREE_MODE", mode);
    qputenv("VEDIT_PLUGIN_PATH", root.toUtf8());
    check("install native provider", QDir().mkpath(plugin) &&
        QFile::copy(library, plugin + QStringLiteral("/provider.so")) &&
        put(plugin + QStringLiteral("/plugin.json"),
            R"({"id":"qt-tree","name":"Qt6 Hierarchy","abi":1,"library":"provider.so"})"));

    ShellOptions options;
    options.stateDir = root + QStringLiteral("/state");
    options.showDefaultPanels = false;
    options.restoreSession = false;
    options.deferSessionRestore = true;
    ApplicationShell shell(options);
    shell.setEditorProvider(vedit::editor::makeEditCoreProvider());
    QPointer<QTreeWidget> tree;
    {
        PluginHost host(shell);
        host.discover();
        shell.startSession();
        host.sendInitialContext();
        if (mode.isEmpty()) {
            check("native widget staged before visibility", shell.panels()->contains(kPanel) &&
                shell.panels()->dock(kPanel) == nullptr && load(trace) == "factory\n");
        } else {
            check("failed native registration leaves no actions or dock", !shell.panels()->contains(kPanel) &&
                !shell.commands()->action(kCommand) && !shell.commands()->action(kToggle));
        }
        if (interact) {
            shell.resize(1024, 680);
            shell.show();
            QApplication::processEvents();
            const QString document = root + QStringLiteral("/top.sv");
            check("opened a real editor buffer", put(document, "module top;\nendmodule\n") &&
                shell.openPaths({document}));
            QApplication::processEvents();
            exerciseTree(shell, tree);
        }
    }
    QApplication::processEvents();
    check("shutdown revokes native dock and actions", !tree && !shell.panels()->contains(kPanel) &&
        !shell.commands()->action(kCommand) && !shell.commands()->action(kToggle));
    const QByteArray expected = interact ? "factory\nselect-u_uart\nshow\nwidget-destroy\nstop\nunload\n"
                                        : "factory\nwidget-destroy\nstop\nunload\n";
    const QByteArray observed = load(trace);
    std::printf("%s", observed.constData());
    check("destroys native widget before stop and unload", observed == expected);
}

} // namespace

int main(int argc, char **argv)
{
    vedit_runtime_init();
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("VEdit native plugin panel test"));
    QTemporaryDir scratch;
    if (!scratch.isValid() || argc != 2) {
        return 2;
    }
    qputenv("XDG_DATA_HOME", scratch.filePath(QStringLiteral("data")).toUtf8());
    qunsetenv("VEDIT_HOST_XDG_DATA_HOME");
    const QString library = QString::fromLocal8Bit(argv[1]);
    runCase(scratch.path(), library, "rendered", {}, true);
    runCase(scratch.path(), library, "unopened", {}, false);
    runCase(scratch.path(), library, "start-fail", "start-fail", false);
    runCase(scratch.path(), library, "factory-fail", "factory-fail", false);
    return failures == 0 ? 0 : 1;
}
