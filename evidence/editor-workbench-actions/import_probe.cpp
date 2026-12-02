#include "app_shell.h"
#include "diagnostics_controller.h"
#include "diagnostics_integration.h"
#include "editor_area.h"
#include "editor_provider.h"
#include "ktexteditor_provider.h"
#include "module_tree_integration.h"
#include "module_tree_panel.h"
#include "panel_registry.h"
#include "project_integration.h"
#include "project_model.h"
#include "realtime_file_scope.h"
#include "runtime_init.h"

#include <QApplication>
#include <QClipboard>
#include <QContextMenuEvent>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QMap>
#include <QMenu>
#include <QMouseEvent>
#include <QTabBar>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTextStream>
#include <QThread>
#include <QToolButton>
#include <QTreeWidget>

#include <algorithm>

namespace {
using namespace Qt::StringLiterals;
using namespace vedit;

bool waitFor(const auto &predicate, int timeoutMs = 15000)
{
    QElapsedTimer timer;
    timer.start();
    while (!predicate() && timer.elapsed() < timeoutMs) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        QThread::msleep(5);
    }
    return predicate();
}

void printRows(QTextStream &out, const QTreeWidgetItem *row, int depth)
{
    QStringList cells;
    for (int column = 0; column < row->columnCount(); ++column) {
        cells.append(row->text(column));
    }
    out << "TREE " << QString(depth * 2, QLatin1Char(' ')) << cells.join(u" | "_s) << '\n';
    for (int index = 0; index < row->childCount(); ++index) {
        printRows(out, row->child(index), depth + 1);
    }
}

void printCatalog(QTextStream &out, const app::ApplicationShell &shell, const QDir &root,
                  const workspace::module_tree::ModuleCatalog &catalog)
{
    const auto relative = [&root](const QString &path) {
        return path.isEmpty() ? QString() : root.relativeFilePath(path);
    };
    const auto relativeList = [&relative](const QStringList &paths) {
        QStringList names;
        for (const QString &path : paths) {
            names.append(relative(path));
        }
        names.sort();
        return names.join(u","_s);
    };
    out << "OBS catalog top=" << catalog.top << " size=" << catalog.fileSetSize
        << " roots=" << catalog.topModuleNames().join(u","_s)
        << " reachable=" << relativeList(catalog.reachableFiles)
        << " outside=" << catalog.outsideModules.join(u","_s) << '\n';
    for (const auto &module : catalog.modules) {
        out << "OBS definition " << module.name << ' ' << relative(module.file) << ':'
            << module.line << ':' << module.column << " unit=" << relative(module.compilationUnit) << '\n';
        QStringList instances;
        for (const auto &instance : module.children) {
            instances.append(u"%1 %2 %3:%4:%5"_s.arg(instance.module, instance.path, relative(instance.file))
                                 .arg(instance.line).arg(instance.column));
        }
        instances.sort();
        for (const QString &instance : instances) {
            out << "OBS instance " << module.name << ' ' << instance << '\n';
        }
    }
    const auto owners = shell.property("vedit.moduleTree.owners").toMap();
    for (auto it = owners.cbegin(); it != owners.cend(); ++it) {
        out << "OBS owner " << it.key() << '=' << relative(it.value().toString()) << '\n';
    }
    const auto closure = shell.property("vedit.moduleTree.closure").toMap();
    for (auto it = closure.cbegin(); it != closure.cend(); ++it) {
        out << "OBS closure " << relative(it.key()) << '=' << relativeList(it.value().toStringList()) << '\n';
    }
    using workspace::diagnostics::realtime_scope::CatalogDependencySites;
    const auto sites = shell.property("vedit.moduleTree.closureSites").value<CatalogDependencySites>();
    QStringList normalizedSites;
    for (auto it = sites.cbegin(); it != sites.cend(); ++it) {
        for (const auto &site : it.value()) {
            normalizedSites.append(u"%1 %2 %3:%4:%5"_s.arg(relative(it.key()), site.module, relative(site.owner))
                                       .arg(site.line).arg(site.column));
        }
    }
    normalizedSites.sort();
    for (const QString &site : normalizedSites) {
        out << "OBS site " << site << '\n';
    }
    for (const char *key : {"vedit.moduleTree.includedDefinitions", "vedit.moduleTree.shadowedFiles",
                            "vedit.diagnostics.projectFiles", "vedit.diagnostics.realtimeFileSet",
                            "vedit.diagnostics.sessionFileSet"}) {
        out << "OBS " << key << '=' << relativeList(shell.property(key).toStringList()) << '\n';
    }
}

QString copyInstancePath(QTreeWidget &tree, QTreeWidgetItem *row)
{
    tree.scrollToItem(row);
    const QRect rect = tree.visualItemRect(row);
    const QPoint point(qMin(rect.center().x(), tree.viewport()->width() - 2), rect.center().y());
    QContextMenuEvent event(QContextMenuEvent::Mouse, point, tree.viewport()->mapToGlobal(point));
    QApplication::sendEvent(tree.viewport(), &event);
    auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
    if (menu == nullptr) {
        return {};
    }
    for (QAction *action : menu->actions()) {
        if (action->text() == u"Copy Instance Path"_s && action->isEnabled()) {
            QApplication::clipboard()->clear();
            menu->close();
            action->trigger();
            return QApplication::clipboard()->text();
        }
    }
    menu->close();
    return {};
}

void collectInstances(QTreeWidget &tree, QTreeWidgetItem *row,
                      QList<QPair<QString, QString>> &observations)
{
    const QString path = copyInstancePath(tree, row);
    if (!path.isEmpty()) {
        observations.append({path, row->text(0)});
    }
    for (int index = 0; index < row->childCount(); ++index) {
        collectInstances(tree, row->child(index), observations);
    }
}

bool checkElaboration(app::ApplicationShell &shell, QTreeWidget &tree, QTextStream &out)
{
    tree.expandAll();
    QApplication::processEvents();
    QList<QPair<QString, QString>> instances;
    for (int index = 0; index < tree.topLevelItemCount(); ++index) {
        auto *row = tree.topLevelItem(index);
        printRows(out, row, 0);
        collectInstances(tree, row, instances);
    }
    std::sort(instances.begin(), instances.end());
    for (const auto &entry : instances) {
        out << "ELAB instance " << entry.first << " module=" << entry.second << '\n';
    }
    const QList<QPair<QString, QString>> expected = {
        {u"qa_top.array_inst[1]"_s, u"leaf_index"_s},
        {u"qa_top.array_inst[2]"_s, u"leaf_index"_s},
        {u"qa_top.array_inst[3]"_s, u"leaf_index"_s},
        {u"qa_top.lane[-1].indexed_instance"_s, u"leaf_index"_s},
        {u"qa_top.lane[0].indexed_instance"_s, u"leaf_index"_s},
        {u"qa_top.lane[1].indexed_instance"_s, u"leaf_index"_s},
        {u"qa_top.left_instance"_s, u"branch"_s},
        {u"qa_top.left_instance.enabled.specialized"_s, u"leaf_left"_s},
        {u"qa_top.right_instance"_s, u"branch"_s},
        {u"qa_top.right_instance.enabled.specialized"_s, u"leaf_right"_s}
    };
    const bool matched = instances == expected;
    out << "ELAB exact instance count=" << instances.size() << " expected=" << expected.size()
        << " pass=" << matched << '\n';
    const QString capture = qEnvironmentVariable("VEDIT_QA_ELABORATION_CAPTURE");
    const bool captured = capture.isEmpty() || shell.grab().save(capture);
    return matched && captured;
}

bool captureProjectTabs(app::ApplicationShell &shell, const QDir &captures, QTextStream &out)
{
    if (!QDir().mkpath(captures.absolutePath())
        || !shell.grab().save(captures.filePath(u"module-tree.png"_s))) {
        return false;
    }
    shell.panels()->showPanel(u"project"_s, &shell);
    auto *tabs = shell.findChild<QTabWidget *>(u"project-tabs"_s);
    if (tabs == nullptr || tabs->count() != 5) {
        return false;
    }
    auto *bar = tabs->tabBar();
    QApplication::processEvents();
    auto *scrollRight = bar->findChild<QToolButton *>(u"ScrollRightButton"_s);
    if (bar->elideMode() != Qt::ElideNone || !bar->usesScrollButtons() || scrollRight == nullptr) {
        return false;
    }
    out << "QA project tab layout width=" << tabs->width() << " elided=false scroll-buttons=true\n";
    int scrolls = 0;
    for (int index = 0; index < tabs->count(); ++index) {
        auto tabIsClickable = [&] {
            const QPoint pos = bar->tabRect(index).center();
            return bar->rect().contains(pos)
                && (!scrollRight->isVisible() || pos.x() < scrollRight->geometry().left());
        };
        for (int step = 0; !tabIsClickable() && step < tabs->count() && scrollRight->isEnabled(); ++step) {
            scrollRight->click();
            QApplication::processEvents();
            ++scrolls;
        }
        if (!tabIsClickable()) {
            return false;
        }
        const QPoint pos = bar->tabRect(index).center();
        const QPoint global = bar->mapToGlobal(pos);
        QMouseEvent press(QEvent::MouseButtonPress, pos, global, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(bar, &press);
        QMouseEvent release(QEvent::MouseButtonRelease, pos, global, Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
        QApplication::sendEvent(bar, &release);
        QApplication::processEvents();
        const QString page = tabs->currentWidget()->objectName();
        const bool selected = tabs->currentIndex() == index && tabs->currentWidget()->isVisible();
        const bool captured = selected && shell.grab().save(captures.filePath(page + u".png"_s));
        out << "QA project tab " << tabs->tabText(index) << " page=" << page << " captured=" << captured << '\n';
        if (!captured) {
            return false;
        }
    }
    out << "QA project tab scroll clicks=" << scrolls << '\n';
    return true;
}
} // namespace

int main(int argc, char **argv)
{
    vedit_runtime_init();
    QApplication application(argc, argv);
    QTextStream out(stdout);
    QTextStream err(stderr);
    if (argc != 2) {
        err << "Usage: import-probe FIXTURE_ROOT\n";
        return 2;
    }
    const QDir root(QFileInfo(QString::fromLocal8Bit(argv[1])).absoluteFilePath());
    QTemporaryDir state;
    if (!state.isValid()) {
        return 2;
    }
    app::ShellOptions options;
    options.stateDir = state.path();
    options.projectRoot = root.path();
    options.restoreSession = false;
    options.showDefaultPanels = false;
    const auto provider = editor::makeEditCoreProvider();
    app::ApplicationShell shell(options);
    shell.editorArea()->setProvider(provider.get());
    shell.editorArea()->ensurePane();
    workspace::IntegrationOptions integration;
    integration.projectRoot = root.path();
    integration.stateDir = state.path();
    workspace::installProject(shell, integration);
    workspace::installModuleTree(shell, integration);
    workspace::installDiagnostics(shell, integration);
    shell.panels()->showPanel(u"module-tree"_s, &shell);
    shell.resize(1280, 860);
    shell.show();
    auto *model = workspace::projectModelForShell(shell);
    auto *controller = workspace::diagnosticsControllerForShell(shell);
    auto *panel = shell.findChild<workspace::module_tree::ModuleTreePanel *>();
    auto *holder = shell.findChild<QObject *>(u"module-tree-holder"_s);
    auto *pane = shell.editorArea()->activePane();
    if (model == nullptr || controller == nullptr || panel == nullptr || holder == nullptr || pane == nullptr) {
        err << "Missing production shell lane\n";
        return 1;
    }
    if (!waitFor([&] { return shell.property("vedit.diagnostics.projectFiles").isValid(); })
        || holder->property("catalogRuns").toInt() != 0 || !model->filelists().isEmpty()) {
        err << "Folder-only mode started catalog or import\n";
        return 1;
    }
    out << "OBS before import catalog-runs=0 filelists=0\n";
    const auto lintSerial = controller->projectPassSerial();
    QString error;
    if (!model->importFilelists({root.filePath(u"sources.f"_s)}, &error)
        || !waitFor([&] { return panel->catalog().valid; })) {
        err << "Import did not produce a catalog " << error << ' ' << panel->catalog().error << '\n';
        return 1;
    }
    if (qEnvironmentVariableIsSet("VEDIT_QA_ELABORATION")) {
        return checkElaboration(shell, *panel->tree(), out) ? 0 : 1;
    }
    auto files = model->files();
    for (QString &file : files) {
        file = root.relativeFilePath(file);
    }
    files.sort();
    const QStringList expectedFiles = {u"rtl/aux.sv"_s, u"rtl/branch.sv"_s, u"rtl/leaf.sv"_s, u"rtl/top.sv"_s};
    const auto catalog = panel->catalog();
    const auto *top = catalog.find(u"qa_top"_s);
    if (files != expectedFiles || catalog.fileSetSize != 4 || top == nullptr
        || top->children.size() != 2 || catalog.find(u"unlisted"_s) != nullptr
        || holder->property("catalogRuns").toInt() != 1 || controller->projectPassSerial() != lintSerial) {
        err << "Unexpected import inputs, module catalog or lint scheduling\n";
        return 1;
    }
    out << "OBS import files=" << files.join(u","_s) << " catalog-runs=1 project-lint-runs=0\n";
    const QString topPath = root.filePath(u"rtl/top.sv"_s);
    const QString branchPath = root.filePath(u"rtl/branch.sv"_s);
    if (!pane->openFile(topPath, &error) || !waitFor([&] {
            return shell.property("vedit.diagnostics.realtimeFileSet").toStringList().contains(branchPath)
                && shell.property("vedit.diagnostics.sessionFileSet").toStringList().contains(branchPath)
                && shell.property("vedit.diagnostics.projectFiles").toStringList().size() == 4;
        })) {
        err << "Opening top did not publish realtime scope " << error << '\n';
        return 1;
    }
    printCatalog(out, shell, root, catalog);
    QTreeWidget *tree = panel->tree();
    for (int index = 0; index < tree->topLevelItemCount(); ++index) {
        printRows(out, tree->topLevelItem(index), 0);
    }
    model->setTop(u"qa_top"_s);
    if (!waitFor([&] { return panel->catalog().valid && panel->catalog().top == u"qa_top"_s; })) {
        err << "Explicit top did not produce a new catalog " << panel->catalog().error << '\n';
        return 1;
    }
    out << "OBS explicit top=" << model->top() << " catalog-runs=" << holder->property("catalogRuns").toInt() << '\n';
    printCatalog(out, shell, root, panel->catalog());
    const QString captures = qEnvironmentVariable("VEDIT_QA_IMPORT_CAPTURES");
    if (!captures.isEmpty() && !captureProjectTabs(shell, QDir(captures), out)) {
        err << "Requested Project tab capture did not complete\n";
        return 1;
    }
    return 0;
}
