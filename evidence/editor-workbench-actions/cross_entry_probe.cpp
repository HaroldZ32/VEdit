#include "../workspace/filetree/file_tree_model.h"
#include "../workspace/filetree/filetree_integration.h"
#include "../workspace/integration.h"
#include "../workspace/jump/jump_registry.h"
#include "../workspace/module_tree/module_tree_panel.h"
#include "../workspace/project/project_integration.h"
#include "../workspace/project/project_model.h"
#include "app_shell.h"
#include "editor_area.h"
#include "editor_provider.h"
#include "../editor/kernel/ktexteditor_provider.h"
#include "panel_registry.h"
#include "runtime_init.h"

#include <KTextEditor/Document>
#include <KTextEditor/View>
#include <QApplication>
#include <QClipboard>
#include <QContextMenuEvent>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QImage>
#include <QLabel>
#include <QMenu>
#include <QTemporaryDir>
#include <QTextStream>
#include <QThread>
#include <QTreeView>
#include <QTreeWidget>
#include <memory>

namespace {
using namespace Qt::StringLiterals;
using namespace vedit;

bool waitFor(const auto &predicate)
{
    QElapsedTimer timer;
    timer.start();
    while (!predicate() && timer.elapsed() < 12000) {
        QApplication::processEvents(QEventLoop::AllEvents, 20);
        QThread::msleep(5);
    }
    return predicate();
}

bool act(QMenu *menu, const QString &label)
{
    if (menu == nullptr) {
        return false;
    }
    for (QAction *action : menu->actions()) {
        if (action->text() == label && action->isEnabled()) {
            menu->close();
            action->trigger();
            return true;
        }
    }
    menu->close();
    return false;
}

bool treeAct(workspace::FileTreeWidget &tree, const QString &path, const QString &label)
{
    const QModelIndex index = tree.model()->indexForPath(path, true);
    if (!index.isValid()) {
        return false;
    }
    tree.view()->scrollTo(index);
    QApplication::processEvents();
    auto *viewport = tree.view()->viewport();
    const QPoint point = tree.view()->visualRect(index).center();
    QContextMenuEvent event(QContextMenuEvent::Mouse, point, viewport->mapToGlobal(point));
    QApplication::sendEvent(viewport, &event);
    return act(qobject_cast<QMenu *>(QApplication::activePopupWidget()), label);
}

bool tabAct(app::EditorPane &pane, const QString &path, const QString &label)
{
    const std::unique_ptr<QMenu> menu(pane.createTabContextMenu(pane.tabIndexForPath(path)));
    return act(menu.get(), label);
}

QByteArray diskBytes(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

bool writeFile(const QString &path, const QByteArray &bytes)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
}

KTextEditor::View *viewFor(app::EditorPane &pane, const QString &path)
{
    QWidget *widget = pane.tabEditorWidget(pane.tabIndexForPath(path));
    auto *view = qobject_cast<KTextEditor::View *>(widget);
    if (view == nullptr && widget != nullptr) {
        view = widget->findChild<KTextEditor::View *>();
    }
    return view;
}

KTextEditor::Document *documentFor(app::EditorPane &pane, const QString &path)
{
    auto *view = viewFor(pane, path);
    return view != nullptr ? view->document() : nullptr;
}

int yellowDelta(const QImage &before, const QImage &after, const QRect &sample)
{
    const QRect region = before.rect().intersected(after.rect()).intersected(sample);
    int count = 0;
    for (int y = region.top(); y <= region.bottom(); ++y) {
        for (int x = region.left(); x <= region.right(); ++x) {
            const QColor pixel = after.pixelColor(x, y);
            if (pixel.red() >= 125 && pixel.green() >= 100 && pixel.red() - pixel.blue() > 35
                && pixel.green() - pixel.blue() > 25 && pixel != before.pixelColor(x, y)) {
                ++count;
            }
        }
    }
    return count;
}

bool jumpToEmptyLine(app::ApplicationShell &shell, app::EditorPane &pane, const QString &project,
                     const QString &direction, const QString &capture, QTextStream &out)
{
    const bool emptyFile = direction == u"empty-jump"_s;
    const QString path = QDir(project).filePath(emptyFile ? u"empty.txt"_s : u"final-empty.txt"_s);
    const QByteArray authored = emptyFile ? QByteArray() : QByteArray("first row\nsecond row\n");
    if (!writeFile(path, authored) || !pane.openFile(path)) {
        return false;
    }
    auto *view = viewFor(pane, path);
    if (view == nullptr || view->document()->lines() < 1) {
        return false;
    }
    const int line = view->document()->lines() - 1;
    const KTextEditor::Cursor cursor(line, 0);
    if (!view->document()->line(line).isEmpty() || !view->setCursorPosition(cursor)) {
        return false;
    }
    view->setFocus();
    QApplication::processEvents();
    const QPoint coordinates = view->cursorToCoordinate(cursor);
    if (coordinates.x() < 0 || coordinates.y() < 0) {
        return false;
    }
    const QSize swatch(qMin(150, view->width() - coordinates.x()), view->fontMetrics().height() + 2);
    const QRect row(coordinates, swatch);
    const QImage before = view->grab().toImage();
    using namespace workspace::jump;
    const auto result = jumpTo(path, line + 1, 1, JumpHighlight::line());
    QApplication::processEvents();
    const QImage after = view->grab().toImage();
    const int painted = yellowDelta(before, after, row);
    const bool focused = shell.editorArea()->activePane() == &pane && view->cursorPosition() == cursor;
    const bool captured = shell.grab().save(capture);
    const bool unchanged = !view->document()->isModified() && diskBytes(path) == authored;
    out << "QA " << direction << " delivered=" << (result.status == JumpStatus::Delivered)
        << " line=" << line + 1 << " painted-yellow-pixels=" << painted
        << " focused=" << focused << " text-unchanged=" << unchanged << " captured=" << captured << '\n';
    return result.status == JumpStatus::Delivered && painted > 15 && focused && unchanged && captured;
}

bool moduleAct(QTreeWidget &tree, QTreeWidgetItem *row, const QString &label)
{
    tree.scrollToItem(row);
    const QRect rect = tree.visualItemRect(row);
    const QPoint point(qMin(rect.center().x(), tree.viewport()->width() - 2), rect.center().y());
    QContextMenuEvent event(QContextMenuEvent::Mouse, point, tree.viewport()->mapToGlobal(point));
    QApplication::sendEvent(tree.viewport(), &event);
    return act(qobject_cast<QMenu *>(QApplication::activePopupWidget()), label);
}

bool duplicateModuleHierarchy(app::ApplicationShell &shell, const QString &project,
                              const QString &capture, QTextStream &out)
{
    shell.panels()->showPanel(u"module-tree"_s, &shell);
    auto *panel = shell.findChild<workspace::module_tree::ModuleTreePanel *>();
    auto *model = workspace::projectModelForShell(shell);
    QString error;
    if (model == nullptr || panel == nullptr
        || !model->importFilelists({QDir(project).filePath(u"sources.f"_s)}, &error)
        || !waitFor([&] { return panel->catalog().valid; })) {
        out << "DUPLICATE fixture import failed " << error << '\n';
        return false;
    }
    QTreeWidget *tree = panel->tree();
    tree->expandAll();
    QApplication::processEvents();
    const auto roots = tree->findItems(u"qa_top"_s, Qt::MatchExactly, 0);
    if (roots.size() != 1) {
        return false;
    }
    QTreeWidgetItem *top = roots.first();
    QTreeWidgetItem *conflict = nullptr;
    QTreeWidgetItem *sibling = nullptr;
    for (int index = 0; index < top->childCount(); ++index) {
        auto *child = top->child(index);
        if (child->text(0) == u"conflict"_s) {
            conflict = child;
        } else if (child->text(0) == u"valid_leaf"_s) {
            sibling = child;
        }
    }
    if (conflict == nullptr || sibling == nullptr) {
        return false;
    }
    for (int index = 0; index < conflict->childCount(); ++index) {
        out << "DUPLICATE displayed descendant " << conflict->child(index)->text(0)
            << ' ' << conflict->child(index)->text(1) << '\n';
    }
    auto *pane = shell.editorArea()->activePane();
    const QString winner = QDir(project).filePath(u"rtl/winner.sv"_s);
    const QString chosenTop = QDir(project).filePath(u"rtl/qa_top.sv"_s);
    const bool conflictCopy = moduleAct(*tree, conflict, u"Copy Instance Path"_s)
        && QApplication::clipboard()->text() == u"qa_top.u_conflict"_s;
    const bool winnerOpen = moduleAct(*tree, conflict, u"Go to Definition"_s)
        && waitFor([&] { return pane->currentFilePath() == winner; });
    const bool siblingCopy = moduleAct(*tree, sibling, u"Copy Instance Path"_s)
        && QApplication::clipboard()->text() == u"qa_top.intact"_s;
    const bool siblingOpen = moduleAct(*tree, sibling, u"Go to Instantiation"_s) && waitFor([&] {
        auto *view = viewFor(*pane, chosenTop);
        return pane->currentFilePath() == chosenTop && view != nullptr && view->cursorPosition().line() == 2;
    });
    const bool captured = shell.grab().save(capture);
    out << "DUPLICATE exact conflict-path=" << conflictCopy << " winner-definition=" << winnerOpen
        << " hidden-unconfirmed-children=" << (conflict->childCount() == 0)
        << " sibling-path=" << siblingCopy << " sibling-instantiation=" << siblingOpen
        << " captured=" << captured << '\n';
    return conflictCopy && winnerOpen && conflict->childCount() == 0 && siblingCopy && siblingOpen && captured;
}
} // namespace

int main(int argc, char **argv)
{
    vedit_runtime_init();
    QApplication application(argc, argv);
    QTextStream out(stdout);
    if (argc != 3) {
        return 2;
    }
    const QString direction = QString::fromLocal8Bit(argv[1]);
    const bool fromTree = direction == u"tree-to-tab"_s;
    const bool emptyJump = direction == u"empty-jump"_s || direction == u"final-empty-jump"_s;
    const bool duplicate = direction == u"duplicate-module"_s;
    if (!fromTree && !emptyJump && !duplicate && direction != u"tab-to-tree"_s) {
        return 2;
    }
    QTemporaryDir tmp;
    const QString project = duplicate ? u"/review-evidence/duplicate-fixture"_s
                                      : tmp.filePath(u"project"_s);
    const QString state = tmp.filePath(u"state"_s);
    const QString leftPath = QDir(project).filePath(u"left.sv"_s);
    const QString rightPath = QDir(project).filePath(u"right.sv"_s);
    const QByteArray leftOriginal = "module left;\nendmodule\n";
    const QByteArray rightOriginal = "module right;\nendmodule\n";
    if (!tmp.isValid() || (!duplicate && (!QDir().mkpath(project)
        || !writeFile(leftPath, leftOriginal) || !writeFile(rightPath, rightOriginal)))) {
        return 2;
    }
    app::ShellOptions options;
    options.stateDir = state;
    options.projectRoot = project;
    options.restoreSession = false;
    options.showDefaultPanels = false;
    const auto provider = editor::makeEditCoreProvider();
    app::ApplicationShell shell(options);
    shell.editorArea()->setProvider(provider.get());
    workspace::installPanels(shell, {project, state});
    shell.panels()->showPanel(u"file-tree"_s, &shell);
    shell.resize(1440, 900);
    shell.show();
    auto *pane = shell.editorArea()->ensurePane();
    if (emptyJump) {
        return jumpToEmptyLine(shell, *pane, project, direction, QString::fromLocal8Bit(argv[2]), out) ? 0 : 1;
    }
    if (duplicate) {
        return duplicateModuleHierarchy(shell, project, QString::fromLocal8Bit(argv[2]), out) ? 0 : 1;
    }
    auto *tree = workspace::fileTreeWidgetForShell(shell);
    if (tree == nullptr || !pane->openFile(leftPath) || !pane->openFile(rightPath)) {
        out << "QA missing file tree or editor tabs\n";
        return 1;
    }
    auto *left = documentFor(*pane, leftPath);
    auto *right = documentFor(*pane, rightPath);
    const QString leftDirty = u"module left;\n// left unsaved\nendmodule\n"_s;
    const QString rightDirty = u"module right;\n// right unsaved\nendmodule\n"_s;
    if (left == nullptr || right == nullptr || !left->setText(leftDirty) || !right->setText(rightDirty)) {
        return 1;
    }
    const bool paths = treeAct(*tree, leftPath, u"Copy Relative Path"_s)
        && QApplication::clipboard()->text() == u"left.sv"_s
        && tabAct(*pane, rightPath, u"Copy Relative Path"_s)
        && QApplication::clipboard()->text() == u"right.sv"_s;
    out << "QA relative clipboard=" << paths << '\n';
    const QString select = u"Select for Compare"_s;
    const QString compare = u"Compare with Selected"_s;
    const bool triggered = fromTree ? treeAct(*tree, leftPath, select) && tabAct(*pane, rightPath, compare)
                                    : tabAct(*pane, leftPath, select) && treeAct(*tree, rightPath, compare);
    QWidget *page = nullptr;
    const bool shown = triggered && waitFor([&] {
        page = shell.findChild<QWidget *>(u"file-comparison"_s);
        if (page == nullptr || !page->isVisibleTo(&shell)) {
            return false;
        }
        const auto *status = page->findChild<QLabel *>(u"compare-status"_s);
        return status != nullptr && status->text().startsWith(u"Difference"_s);
    });
    auto *leftView = shown ? page->findChild<KTextEditor::View *>(u"compare-left-editor"_s) : nullptr;
    auto *rightView = shown ? page->findChild<KTextEditor::View *>(u"compare-right-editor"_s) : nullptr;
    const bool buffers = leftView != nullptr && rightView != nullptr
        && leftView->document() == left && rightView->document() == right
        && left->isModified() && right->isModified() && left->text() == leftDirty && right->text() == rightDirty;
    const bool disk = diskBytes(leftPath) == leftOriginal && diskBytes(rightPath) == rightOriginal;
    const bool captured = shown && shell.grab().save(QString::fromLocal8Bit(argv[2]));
    out << "QA " << direction << " triggered=" << triggered << " shown=" << shown
        << " dirty-documents-shared=" << buffers << " disk-unchanged=" << disk << " captured=" << captured << '\n';
    return paths && triggered && shown && buffers && disk && captured ? 0 : 1;
}
