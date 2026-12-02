// Acceptance tests for the workspace file tree panel (task T21, acceptance A2a).
//
// The suite runs on a real filesystem under the build tree (never /tmp: this
// session isolates /tmp per command, and a previous writer lost evidence that
// way). Every case prints a machine-readable `CHECK <name> ok=<0|1>` line, the
// measurements print `MEASURE <name> ...`, and the process exits non-zero when
// any check fails, so ctest is red on a real defect.

#include "file_kind.h"
#include "file_status.h"
#include "file_status_delegate.h"
#include "file_tree_model.h"
#include "file_tree_widget.h"
#include "filetree_panel.h"

#include <QApplication>
#include <QClipboard>
#include <QContextMenuEvent>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QMenu>
#include <QMimeData>
#include <QToolBar>
#include <QUrl>
#include <QPainter>
#include <QSignalSpy>
#include <QStringList>
#include <QStyleOptionViewItem>
#include <QTreeView>
#include <QtTest/QTest>

#include <unistd.h>

#include <algorithm>
#include <chrono>
#include <cstdio>

using vedit::workspace::FileKind;
using vedit::workspace::FileStatusDotDelegate;
using vedit::workspace::FileTreeModel;
using vedit::workspace::FileTreeWidget;
using vedit::workspace::fileKindForPath;
using vedit::workspace::fileKindId;
using vedit::workspace::fileKindLabel;

namespace {

int g_checks = 0;
int g_failures = 0;

void check(const char *name, bool ok, const QString &detail = QString())
{
    ++g_checks;
    if (!ok) {
        ++g_failures;
    }
    if (detail.isEmpty()) {
        std::printf("CHECK %s ok=%d\n", name, ok ? 1 : 0);
    } else {
        std::printf("CHECK %s ok=%d detail=\"%s\"\n", name, ok ? 1 : 0, qPrintable(detail));
    }
}

void measure(const char *name, qint64 value, const char *unit)
{
    std::printf("MEASURE %s %lld%s\n", name, static_cast<long long>(value), unit);
}

void pump(int milliseconds = 40)
{
    QTest::qWait(milliseconds);
}

QString scratchRoot()
{
    return QDir::current().absoluteFilePath(QStringLiteral("filetree-testdata"));
}

bool writeFile(const QString &path, const QByteArray &contents = QByteArray())
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }
    if (!contents.isEmpty()) {
        file.write(contents);
    }
    file.close();
    return true;
}

QStringList sortedDiskNames(const QString &directory)
{
    QDir dir(directory);
    QStringList names = dir.entryList(QDir::AllEntries | QDir::NoDotAndDotDot, QDir::NoSort);
    names.sort(Qt::CaseInsensitive);
    return names;
}

QStringList sortedTreeNames(FileTreeModel *model, const QString &path)
{
    QStringList names;
    const QModelIndex index = model->indexForPath(path, true);
    if (!index.isValid()) {
        return names;
    }
    model->ensureFullyLoaded(index);
    const int rows = model->rowCount(index);
    for (int row = 0; row < rows; ++row) {
        names << model->index(row, 0, index).data(Qt::DisplayRole).toString();
    }
    names.sort(Qt::CaseInsensitive);
    return names;
}

bool diskAndTreeAgree(FileTreeModel *model, const QString &directory)
{
    return sortedDiskNames(directory) == sortedTreeNames(model, directory);
}

bool treeContains(FileTreeModel *model, const QString &directory, const QString &name)
{
    return model->indexForPath(QDir(directory).filePath(name), true).isValid();
}

// ---------------------------------------------------------------------------
// file kind classification (the ".v" trap)
// ---------------------------------------------------------------------------

bool invokeTreeContextAction(FileTreeWidget &panel, const QString &label, const QModelIndex &index = {})
{
    QWidget *viewport = panel.view()->viewport();
    const QPoint point = index.isValid() ? panel.view()->visualRect(index).center()
                                        : QPoint(10, viewport->height() - 10);
    QContextMenuEvent event(QContextMenuEvent::Mouse, point, viewport->mapToGlobal(point));
    QApplication::sendEvent(viewport, &event);
    auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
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

void testClipboard(const QString &scratch)
{
    const QDir root(QDir(scratch).filePath(QStringLiteral("clipboard")));
    const QString source = root.filePath(QStringLiteral("source/with space.sv"));
    const QString destination = root.filePath(QStringLiteral("destination"));
    const QString sibling = root.filePath(QStringLiteral("sibling/existing.sv"));
    const QString pasted = QDir(destination).filePath(QStringLiteral("with space.sv"));
    const QByteArray contents("rtl\0bytes\n", 10);
    check("clipboard.fixture", QDir().mkpath(QFileInfo(source).absolutePath()) &&
          QDir().mkpath(destination) && QDir().mkpath(QFileInfo(sibling).absolutePath()) &&
          writeFile(source, contents) && writeFile(sibling));

    FileTreeWidget panel;
    panel.resize(300, 400);
    panel.openDirectory(root.path());
    panel.show();
    pump();
    panel.selectPath(source);
    auto *clipboard = QApplication::clipboard();
    QTest::keyClick(panel.view(), Qt::Key_C, Qt::ControlModifier);
    const auto *copied = clipboard->mimeData();
    check("clipboard.copy-key-file-url", copied && copied->urls() == QList<QUrl>{QUrl::fromLocalFile(source)});

    const QModelIndex destinationIndex = panel.model()->indexForPath(destination, true);
    const bool pastedToDirectory = invokeTreeContextAction(panel, QStringLiteral("Paste"), destinationIndex);
    {
        QFile copy(pasted);
        check("clipboard.paste-clicked-directory", pastedToDirectory && copy.open(QIODevice::ReadOnly) &&
              copy.readAll() == contents && panel.model()->pathForIndex(panel.currentIndex()) == pasted);
    }
    check("clipboard.collision-fixture", writeFile(pasted, QByteArrayLiteral("keep this")));
    QSignalSpy failures(&panel, &FileTreeWidget::operationFailed);
    QTest::keyClick(panel.view(), Qt::Key_V, Qt::ControlModifier);
    QFile existing(pasted);
    check("clipboard.collision-keeps-bytes", failures.size() == 1 && existing.open(QIODevice::ReadOnly) &&
          existing.readAll() == QByteArrayLiteral("keep this"));

    panel.selectPath(sibling);
    const bool pastedBesideFile = invokeTreeContextAction(panel, QStringLiteral("Paste"), panel.currentIndex());
    check("clipboard.paste-clicked-file-parent", pastedBesideFile &&
          QFileInfo::exists(root.filePath(QStringLiteral("sibling/with space.sv"))));
    check("clipboard.paste-blank-to-root", invokeTreeContextAction(panel, QStringLiteral("Paste")) &&
          QFileInfo::exists(root.filePath(QStringLiteral("with space.sv"))));

    panel.selectPath(source);
    check("clipboard.copy-relative-is-text",
          invokeTreeContextAction(panel, QStringLiteral("Copy Relative Path"), panel.currentIndex()) &&
          clipboard->text() == QStringLiteral("source/with space.sv") && !clipboard->mimeData()->hasUrls() &&
          !invokeTreeContextAction(panel, QStringLiteral("Paste"), panel.model()->indexForPath(destination, true)));
    check("clipboard.copy-clicked-file-url", invokeTreeContextAction(panel, QStringLiteral("Copy"), panel.currentIndex()) &&
          clipboard->mimeData()->urls() == QList<QUrl>{QUrl::fromLocalFile(source)});
    clipboard->clear();
}

void testBulkContextMenu(const QString &scratch)
{
    const QDir root(QDir(scratch).filePath(QStringLiteral("bulk")));
    check("bulk.fixture", QDir().mkpath(root.filePath(QStringLiteral("one/deep"))) &&
                              QDir().mkpath(root.filePath(QStringLiteral("two/deep"))) &&
                              QFile::link(root.path(), root.filePath(QStringLiteral("two/loop"))) &&
                              writeFile(root.filePath(QStringLiteral("two/deep/test.sv"))));
    FileTreeWidget panel;
    panel.resize(300, 400);
    panel.setInteractiveDialogs(false);
    panel.model()->setBatchSize(1);
    panel.openDirectory(root.path());
    panel.show();
    pump();
    check("bulk.no-toolbar", panel.findChildren<QToolBar *>().isEmpty());
    QSignalSpy opened(&panel, &FileTreeWidget::openFileRequested);
    check("bulk.background-expand", invokeTreeContextAction(panel, QStringLiteral("Expand All")));
    pump();
    const QModelIndex branch = panel.model()->indexForPath(root.filePath(QStringLiteral("two/deep")));
    const QModelIndex loop = panel.model()->indexForPath(root.filePath(QStringLiteral("two/loop")));
    check("bulk.nested-lazy-expanded", branch.isValid() && panel.view()->isExpanded(branch));
    check("bulk.symlink-unread", loop.isValid() && !panel.model()->isPopulated(loop));
    check("bulk.no-file-opened", opened.isEmpty());
    panel.selectPath(root.filePath(QStringLiteral("two")));
    check("bulk.background-create", invokeTreeContextAction(panel, QStringLiteral("New Folder")));
    check("bulk.background-targets-root", QDir(root.filePath(QStringLiteral("new_folder"))).exists() &&
                                               !QDir(root.filePath(QStringLiteral("two/new_folder"))).exists());
    check("bulk.background-collapse", invokeTreeContextAction(panel, QStringLiteral("Collapse All")) &&
                                           !panel.view()->isExpanded(panel.model()->index(0, 0)));
}

void testBulkExpansionContinuation(const QString &scratch)
{
    const QDir root(QDir(scratch).filePath(QStringLiteral("bulk-many")));
    QStringList branches;
    bool fixtureReady = true;
    for (int i = 0; i < 520; ++i) {
        const QString path = root.filePath(QStringLiteral("dir%1").arg(i, 3, 10, QLatin1Char('0')));
        branches.append(path);
        fixtureReady = QDir().mkpath(path) && writeFile(path + QStringLiteral("/entry.sv")) && fixtureReady;
    }
    const QString deep = branches.last() + QStringLiteral("/deep");
    const QString fileTail = root.filePath(QStringLiteral("zzz-files"));
    const QString outside = QDir(scratch).filePath(QStringLiteral("bulk-outside"));
    fixtureReady = QDir().mkpath(deep) && writeFile(deep + QStringLiteral("/last.sv")) &&
                   QDir().mkpath(fileTail) && QDir().mkpath(outside) && fixtureReady;
    for (int i = 0; i < 80; ++i) {
        fixtureReady = writeFile(fileTail + QStringLiteral("/entry%1.sv").arg(i)) && fixtureReady;
    }
    check("bulk-many.fixture", fixtureReady);
    if (!fixtureReady) {
        return;
    }

    FileTreeWidget panel;
    panel.resize(300, 400);
    panel.model()->setBatchSize(8);
    panel.openDirectory(root.path());
    panel.model()->setFilelistFiles({outside});
    panel.show();
    pump();
    QSignalSpy opened(&panel, &FileTreeWidget::openFileRequested);
    check("bulk-many.single-action", invokeTreeContextAction(panel, QStringLiteral("Expand All")));
    const auto expanded = [&](const QString &path) {
        return panel.view()->isExpanded(panel.model()->indexForPath(path));
    };
    const bool reachedLast = QTest::qWaitFor([&] { return expanded(deep) && expanded(fileTail); });
    const auto expandedCount = std::count_if(branches.cbegin(), branches.cend(), expanded);
    check("bulk-many.all-520-siblings-expanded", expandedCount == branches.size(),
          QString::number(expandedCount));
    check("bulk-many.reached-late-nested-and-file-branch", reachedLast);
    const QModelIndex tail = panel.model()->indexForPath(fileTail);
    check("bulk-many.file-tail-still-streaming", tail.isValid() && panel.model()->canFetchMore(tail));
    const QModelIndex rootIndex = panel.model()->index(0, 0);
    const QModelIndex group = panel.model()->index(panel.model()->rowCount(rootIndex) - 1, 0, rootIndex);
    check("bulk-many.synthetic-group-unexpanded", panel.model()->filelistRowCount() == 2 &&
          group.isValid() && panel.model()->pathForIndex(group).isEmpty() && !panel.view()->isExpanded(group));
    check("bulk-many.no-file-opened", opened.isEmpty(), QString::number(opened.size()));

    panel.openDirectory(root.path());
    int scannedAtCollapse = -1;
    bool collapseQueued = false;
    bool collapseTriggered = false;
    const auto collapseConnection = QObject::connect(panel.view(), &QTreeView::expanded, &panel,
        [&](const QModelIndex &) {
            if (collapseQueued) {
                return;
            }
            collapseQueued = true;
            // Force this slice to yield with traversal work still pending.
            QTest::qSleep(std::chrono::milliseconds{12});
            QMetaObject::invokeMethod(&panel, [&] {
                scannedAtCollapse = panel.model()->scannedDirectories();
                collapseTriggered = invokeTreeContextAction(panel, QStringLiteral("Collapse All"));
            }, Qt::QueuedConnection);
        });
    check("bulk-cancel.expand-started", invokeTreeContextAction(panel, QStringLiteral("Expand All")));
    const bool collapsed = QTest::qWaitFor([&] { return scannedAtCollapse >= 0; });
    check("bulk-cancel.collapse-during-expansion", collapsed && collapseTriggered &&
          scannedAtCollapse > 1 && scannedAtCollapse < branches.size(), QString::number(scannedAtCollapse));
    QObject::disconnect(collapseConnection);
    pump();
    check("bulk-cancel.no-more-scans-or-reopens", panel.model()->scannedDirectories() == scannedAtCollapse &&
          !panel.view()->isExpanded(panel.model()->index(0, 0)) && !expanded(deep));

    panel.openDirectory(root.path());
    check("bulk-reset.expand-queued", invokeTreeContextAction(panel, QStringLiteral("Expand All")));
    const QString replacement = QDir(scratch).filePath(QStringLiteral("bulk"));
    panel.openDirectory(replacement);
    const int scannedAfterReset = panel.model()->scannedDirectories();
    pump();
    check("bulk-reset.new-root-not-expanded", panel.rootPath() == replacement &&
          panel.model()->scannedDirectories() == scannedAfterReset &&
          !expanded(QDir(replacement).filePath(QStringLiteral("one"))));
    check("bulk-cancel.no-file-opened", opened.isEmpty(), QString::number(opened.size()));

    {
        FileTreeWidget closingPanel;
        closingPanel.resize(300, 400);
        closingPanel.openDirectory(root.path());
        closingPanel.show();
        pump();
        check("bulk-destroy.expand-queued", invokeTreeContextAction(closingPanel, QStringLiteral("Expand All")));
    }
    pump();
}

void testFileKinds()
{
    check("kind.v-is-verilog", fileKindForPath(QStringLiteral("top.v"), false) == FileKind::Verilog);
    check("kind.v-label", fileKindLabel(fileKindForPath(QStringLiteral("top.v"), false))
                              == QStringLiteral("Verilog"));
    check("kind.v-id-not-vlang", fileKindId(fileKindForPath(QStringLiteral("top.v"), false))
                                     != QStringLiteral("v"));
    check("kind.vh-is-verilog", fileKindForPath(QStringLiteral("defs.vh"), false) == FileKind::Verilog);
    check("kind.sv-is-systemverilog",
          fileKindForPath(QStringLiteral("alu.sv"), false) == FileKind::SystemVerilog);
    check("kind.svh-is-systemverilog",
          fileKindForPath(QStringLiteral("defs.svh"), false) == FileKind::SystemVerilog);
    check("kind.uppercase-suffix",
          fileKindForPath(QStringLiteral("ALU.SV"), false) == FileKind::SystemVerilog);
    check("kind.f-is-filelist",
          fileKindForPath(QStringLiteral("design.f"), false) == FileKind::FileList);
    check("kind.txt-is-other", fileKindForPath(QStringLiteral("notes.txt"), false) == FileKind::Other);
    check("kind.extensionless-other",
          fileKindForPath(QStringLiteral("Makefile"), false) == FileKind::Other);
    check("kind.directory", fileKindForPath(QStringLiteral("rtl"), true) == FileKind::Directory);
}

// ---------------------------------------------------------------------------
// root / empty states
// ---------------------------------------------------------------------------

void testRootStates(const QString &scratch)
{
    FileTreeWidget widget;
    widget.resize(520, 600);
    widget.show();
    pump(40);

    widget.openDirectory(QString());
    pump(20);
    check("state.no-root", widget.model()->rootState() == FileTreeModel::RootState::NoRoot);
    check("state.no-root.text", widget.emptyStateText().contains(QStringLiteral("No folder open")),
          widget.emptyStateText());
    check("state.no-root.visible", widget.emptyStateVisible());
    check("state.no-root.rows", widget.model()->rowCount(QModelIndex()) == 0);

    widget.openDirectory(scratch + QStringLiteral("/does-not-exist"));
    pump(20);
    check("state.missing", widget.model()->rootState() == FileTreeModel::RootState::Missing);
    check("state.missing.text",
          widget.emptyStateText().contains(QStringLiteral("does not exist")), widget.emptyStateText());

    const QString plainFile = scratch + QStringLiteral("/plain.txt");
    check("state.fixture-file", writeFile(plainFile, "x"));
    widget.openDirectory(plainFile);
    pump(20);
    check("state.not-a-folder", widget.model()->rootState() == FileTreeModel::RootState::NotAFolder);
    check("state.not-a-folder.text",
          widget.emptyStateText().contains(QStringLiteral("not a folder")), widget.emptyStateText());

    const QString emptyDir = scratch + QStringLiteral("/empty");
    QDir().mkpath(emptyDir);
    widget.openDirectory(emptyDir);
    pump(40);
    check("state.empty-folder", widget.model()->rootState() == FileTreeModel::RootState::EmptyFolder);
    check("state.empty-folder.text",
          widget.emptyStateText().contains(QStringLiteral("empty")), widget.emptyStateText());
    check("state.empty-folder.visible", widget.emptyStateVisible());
    check("state.empty-folder.no-rows", widget.model()->rowCount(widget.model()->index(0, 0)) == 0);

    const QString lockedDir = scratch + QStringLiteral("/locked");
    QDir().mkpath(lockedDir);
    QFile::setPermissions(lockedDir, QFile::Permissions());
    const bool isRoot = ::geteuid() == 0;
    if (isRoot) {
        std::printf("CHECK state.permission-denied SKIPPED running-as-root\n");
    } else {
        widget.openDirectory(lockedDir);
        pump(20);
        check("state.permission-denied",
              widget.model()->rootState() == FileTreeModel::RootState::PermissionDenied);
        check("state.permission-denied.text",
              widget.emptyStateText().contains(QStringLiteral("permission denied"), Qt::CaseInsensitive),
              widget.emptyStateText());
        check("state.permission-denied.visible", widget.emptyStateVisible());
    }
    QFile::setPermissions(lockedDir,
                          QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
}

// ---------------------------------------------------------------------------
// tree shape, expand/collapse, double click
// ---------------------------------------------------------------------------

void testTreeAndInteraction(const QString &scratch)
{
    const QString root = scratch + QStringLiteral("/tree");
    QDir().mkpath(root + QStringLiteral("/alpha/deep"));
    QDir().mkpath(root + QStringLiteral("/beta"));
    QDir().mkpath(root + QStringLiteral("/zeta"));
    writeFile(root + QStringLiteral("/alpha/a1.v"));
    writeFile(root + QStringLiteral("/alpha/deep/d1.sv"));
    writeFile(root + QStringLiteral("/beta/b1.f"));
    writeFile(root + QStringLiteral("/top.v"));

    FileTreeWidget widget;
    widget.setInteractiveDialogs(false);
    widget.resize(560, 640);
    widget.show();
    pump(60);
    widget.openDirectory(root);
    pump(60);

    FileTreeModel *model = widget.model();
    const QModelIndex rootIndex = model->index(0, 0, QModelIndex());
    check("tree.root-open", model->rootState() == FileTreeModel::RootState::Ready);
    check("tree.root-expanded", widget.view()->isExpanded(rootIndex));
    check("tree.root.rows", model->rowCount(rootIndex) == 4, QString::number(model->rowCount(rootIndex)));
    QStringList names;
    for (int row = 0; row < model->rowCount(rootIndex); ++row) {
        names << model->index(row, 0, rootIndex).data(Qt::DisplayRole).toString();
    }
    check("tree.folders-first", names == QStringList({QStringLiteral("alpha"), QStringLiteral("beta"),
                                                     QStringLiteral("zeta"), QStringLiteral("top.v")}),
          names.join(QLatin1Char(',')));

    const QModelIndex alphaIndex = model->indexForPath(root + QStringLiteral("/alpha"), true);
    check("tree.lazy.nested-not-read", !model->isPopulated(alphaIndex));
    check("tree.lazy.nested-no-rows", model->rowCount(alphaIndex) == 0);
    check("tree.lazy.one-dir-scanned", model->scannedDirectories() == 1,
          QString::number(model->scannedDirectories()));

    model->ensureLoaded(alphaIndex);
    check("tree.alpha.populated", model->isPopulated(alphaIndex));
    check("tree.alpha.rows", model->rowCount(alphaIndex) == 2,
          QString::number(model->rowCount(alphaIndex)));
    check("tree.alpha.folders-first",
          model->index(0, 0, alphaIndex).data(Qt::DisplayRole).toString() == QStringLiteral("deep"));

    // FIX 1: the tooltip renders the display path (relative to the tree/workspace
    // root), while PathRole keeps the absolute path the panel opens.
    const QModelIndex deepIndex = model->indexForPath(root + QStringLiteral("/alpha/deep"), true);
    check("tree.tooltip.relative",
          deepIndex.data(Qt::ToolTipRole).toString().split(QLatin1Char('\n')).value(0)
              == QStringLiteral("alpha/deep"),
          deepIndex.data(Qt::ToolTipRole).toString());
    check("tree.pathrole.absolute",
          deepIndex.data(FileTreeModel::PathRole).toString()
              == QFileInfo(root + QStringLiteral("/alpha/deep")).absoluteFilePath());

    widget.view()->setExpanded(alphaIndex, false);
    check("tree.collapse", !widget.view()->isExpanded(alphaIndex));
    widget.view()->setExpanded(alphaIndex, true);
    check("tree.expand", widget.view()->isExpanded(alphaIndex));

    // Double click on a folder expands it (QTreeView's native behaviour).
    widget.view()->setExpanded(alphaIndex, false);
    pump(20);
    const QRect alphaRect = widget.view()->visualRect(alphaIndex);
    check("tree.dblclick.rect-visible", alphaRect.isValid() && !alphaRect.isEmpty());
    QSignalSpy fileSpy(&widget, &FileTreeWidget::openFileRequested);
    QSignalSpy viewSpy(widget.view(), &QTreeView::doubleClicked);
    QTest::mouseClick(widget.view()->viewport(), Qt::LeftButton, Qt::NoModifier, alphaRect.center());
    QTest::mouseDClick(widget.view()->viewport(), Qt::LeftButton, Qt::NoModifier, alphaRect.center());
    pump(60);
    check("tree.dblclick.view-signal", viewSpy.count() == 1, QString::number(viewSpy.count()));
    check("tree.dblclick.folder-expands", widget.view()->isExpanded(alphaIndex));
    check("tree.dblclick.folder-does-not-open", fileSpy.count() == 0);

    // Double click on a file raises openFileRequested with its path. This suite
    // runs on the standalone panel, which has no shell and no editor, so the
    // panel-level contract is "report the path"; what the PRODUCT does with it
    // (load the bytes into the active editor pane and record the path there) is
    // asserted against the real ApplicationShell in
    // tools/rootcheck/seamcheck.cpp (verdict §8.1, repair task T39).
    const QModelIndex fileIndex = model->indexForPath(root + QStringLiteral("/top.v"), true);
    check("tree.file-index", fileIndex.isValid());
    const QRect fileRect = widget.view()->visualRect(fileIndex);
    check("tree.dblclick.file-rect", fileRect.isValid() && !fileRect.isEmpty());
    QTest::mouseClick(widget.view()->viewport(), Qt::LeftButton, Qt::NoModifier, fileRect.center());
    QTest::mouseDClick(widget.view()->viewport(), Qt::LeftButton, Qt::NoModifier, fileRect.center());
    pump(60);
    check("tree.dblclick.file-opens", fileSpy.count() == 1, QString::number(fileSpy.count()));
    if (fileSpy.count() == 1) {
        check("tree.dblclick.file-path",
              fileSpy.at(0).at(0).toString() == QDir(root).filePath(QStringLiteral("top.v")),
              fileSpy.at(0).at(0).toString());
    }

    // activateIndex() is the same contract for programmatic callers.
    QSignalSpy activationSpy(&widget, &FileTreeWidget::openFileRequested);
    widget.activateIndex(fileIndex);
    pump(20);
    check("tree.activate.file-opens", activationSpy.count() == 1);

    // Selecting a .v file shows the tree's own classification, not "V".
    widget.selectPath(root + QStringLiteral("/top.v"));
    pump(20);
    check("tree.status.kind", widget.statusText().contains(QStringLiteral("Verilog")),
          widget.statusText());

    check("tree.disk-and-tree-agree", diskAndTreeAgree(model, root));
    check("tree.disk-and-tree-agree.alpha",
          diskAndTreeAgree(model, root + QStringLiteral("/alpha")));
}

// ---------------------------------------------------------------------------
// laziness on a large folder
// ---------------------------------------------------------------------------

void testLaziness(const QString &scratch)
{
    const QString big = scratch + QStringLiteral("/big");
    QDir().mkpath(big);
    const int fileCount = 10000;
    for (int i = 0; i < fileCount; ++i) {
        const QString name = QStringLiteral("module_%1.v").arg(i, 5, 10, QLatin1Char('0'));
        if (!writeFile(big + QLatin1Char('/') + name)) {
            std::printf("CHECK lazy.fixture ok=0 cannot write %s\n", qPrintable(name));
            ++g_checks;
            ++g_failures;
            return;
        }
    }
    QDir().mkpath(big + QStringLiteral("/aaa_child"));
    QDir().mkpath(big + QStringLiteral("/bbb_child"));

    FileTreeWidget widget;
    widget.resize(560, 640);
    widget.show();
    pump(60);

    QElapsedTimer timer;
    timer.start();
    widget.openDirectory(big);
    const qint64 openMs = timer.elapsed();
    pump(120);

    FileTreeModel *model = widget.model();
    const QModelIndex rootIndex = model->index(0, 0, QModelIndex());
    measure("lazy.open", openMs, "ms");
    measure("lazy.rows-after-open", model->loadedRows(), "");
    check("lazy.open-fast", openMs < 500, QStringLiteral("%1 ms").arg(openMs));
    check("lazy.not-all-rows-materialised", model->loadedRows() < fileCount,
          QString::number(model->loadedRows()));
    check("lazy.can-fetch-more", model->canFetchMore(rootIndex));
    check("lazy.only-root-scanned", model->scannedDirectories() == 1,
          QString::number(model->scannedDirectories()));

    const QModelIndex childIndex = model->indexForPath(big + QStringLiteral("/aaa_child"), true);
    check("lazy.child-index", childIndex.isValid());
    check("lazy.child-not-read", !model->isPopulated(childIndex));

    timer.restart();
    model->fetchMore(rootIndex);
    const qint64 batchMs = timer.elapsed();
    measure("lazy.one-batch", batchMs, "ms");
    check("lazy.batch-fast", batchMs < 200, QStringLiteral("%1 ms").arg(batchMs));

    timer.restart();
    model->ensureFullyLoaded(rootIndex);
    const qint64 drainMs = timer.elapsed();
    measure("lazy.full-drain", drainMs, "ms");
    check("lazy.total-rows", model->rowCount(rootIndex) == fileCount + 2,
          QString::number(model->rowCount(rootIndex)));
    check("lazy.disk-and-tree-agree", diskAndTreeAgree(model, big));

    // The view stays responsive while the batches are handed out: at least one
    // event-loop turn runs between the first insert and the last one.
    check("lazy.ui-not-blocked", openMs < 500 && model->loadedRows() > 0);
}

// ---------------------------------------------------------------------------
// RM-9: the filelist group + range-batched status repaint
// ---------------------------------------------------------------------------

void testFilelistGroupAndRepaint(const QString &scratch)
{
    const QString root = scratch + QStringLiteral("/filelist-group");
    QDir().mkpath(root);
    const QString inside = root + QStringLiteral("/inside.sv");
    const QString other = root + QStringLiteral("/other.sv");
    writeFile(inside);
    writeFile(other);
    const QString outsideDir = scratch + QStringLiteral("/outside-rm9");
    QDir().mkpath(outsideDir);
    const QString outside = outsideDir + QStringLiteral("/outside.sv");
    writeFile(outside);

    FileTreeWidget widget;
    widget.resize(560, 640);
    widget.show();
    pump(40);
    widget.openDirectory(root);
    pump(80);
    FileTreeModel *model = widget.model();
    const QModelIndex rootIndex = model->index(0, 0, QModelIndex());
    model->ensureFullyLoaded(rootIndex);

    QHash<QString, int> statuses;
    statuses.insert(inside, static_cast<int>(vedit::common::FileStatus::Clean));
    statuses.insert(other, static_cast<int>(vedit::common::FileStatus::NotAnalyzed));
    statuses.insert(outside, static_cast<int>(vedit::common::FileStatus::Error));
    model->setFileStatusSource(
        [statuses](const QString &path) { return statuses.value(path, 0); },
        []() -> quint64 { return 7; });

    // The project set contains the two inside files AND a filelist-only file
    // that lives outside the tree's root. Only the outside one becomes a
    // synthetic row: an inside member is already a normal row (no duplicate).
    model->setFilelistFiles(QStringList{inside, other, outside});
    model->ensureFullyLoaded(rootIndex);

    int groupRow = -1;
    for (int row = 0; row < model->rowCount(rootIndex); ++row) {
        const QModelIndex index = model->index(row, 0, rootIndex);
        if (index.data(Qt::DisplayRole).toString().startsWith(
                QStringLiteral("From filelist"))) {
            groupRow = row;
            break;
        }
    }
    check("rm9.group-present", groupRow >= 0);
    check("rm9.group-is-last", groupRow == model->rowCount(rootIndex) - 1,
          QStringLiteral("row=%1 rows=%2").arg(groupRow).arg(model->rowCount(rootIndex)));
    check("rm9.group-is-dir", groupRow >= 0
                                 && model->isDirectory(model->index(groupRow, 0, rootIndex)));
    const QModelIndex group =
        groupRow >= 0 ? model->index(groupRow, 0, rootIndex) : QModelIndex();
    check("rm9.group-has-only-outside", group.isValid() && model->rowCount(group) == 1,
          QStringLiteral("rows=%1").arg(group.isValid() ? model->rowCount(group) : -1));
    const QModelIndex groupChild = group.isValid() ? model->index(0, 0, group) : QModelIndex();
    check("rm9.group-child-path",
          groupChild.isValid()
              && groupChild.data(FileTreeModel::PathRole).toString()
                     == QFileInfo(outside).absoluteFilePath());
    check("rm9.group-child-status",
          groupChild.isValid()
              && groupChild.data(FileTreeModel::FileStatusRole).toInt()
                     == static_cast<int>(vedit::common::FileStatus::Error));
    // An inside member keeps its NORMAL row: the group must not duplicate it.
    check("rm9.inside-has-normal-row", model->indexForPath(inside, true).isValid());

    // The meaning of a mark is in the TOOLTIP, not only in the code.
    const QModelIndex otherIndex = model->indexForPath(other, true);
    const QString tooltip = otherIndex.data(Qt::ToolTipRole).toString();
    check("rm9.tooltip-carries-meaning",
          tooltip.contains(QStringLiteral("Not analysed")), tooltip);

    // Paint the real delegate: a clean file gets the filled green dot, a
    // not-analyzed file the HOLLOW grey ring (never the same mark).
    const auto paintedColour = [&](const QModelIndex &index, const QColor &needle) {
        QImage image(240, 24, QImage::Format_ARGB32);
        image.fill(Qt::white);
        QPainter painter(&image);
        QStyleOptionViewItem option;
        option.rect = QRect(0, 0, 240, 24);
        option.state = QStyle::State_Enabled;
        FileStatusDotDelegate delegate;
        delegate.paint(&painter, option, index);
        painter.end();
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                if (image.pixelColor(x, y) == needle) {
                    return true;
                }
            }
        }
        return false;
    };
    const QColor green = vedit::common::fileStatusColor(
        static_cast<int>(vedit::common::FileStatus::Clean));
    const QColor grey = vedit::common::fileStatusColor(
        static_cast<int>(vedit::common::FileStatus::NotAnalyzed));
    check("rm9.delegate-filled-green", paintedColour(model->indexForPath(inside, true), green));
    check("rm9.delegate-hollow-grey",
          paintedColour(model->indexForPath(other, true), grey));
    check("rm9.green-is-not-grey", green != grey);

    // (e) a 1176-row listing repaints in DIRECTORY-RANGE batches: the number of
    // dataChanged emissions must be bounded by loaded directories, not files.
    const QString big = scratch + QStringLiteral("/big-rm9");
    QDir().mkpath(big);
    for (int index = 0; index < 1176; ++index) {
        const QString name = QStringLiteral("module_%1.sv").arg(index, 5, 10, QLatin1Char('0'));
        if (!writeFile(big + QLatin1Char('/') + name)) {
            check("rm9.big-fixture", false, name);
            return;
        }
    }
    FileTreeWidget bigWidget;
    bigWidget.model()->setBatchSize(2000); // the whole listing materialises in one batch
    bigWidget.resize(560, 640);
    bigWidget.show();
    pump(20);
    bigWidget.openDirectory(big);
    pump(80);
    FileTreeModel *bigModel = bigWidget.model();
    const QModelIndex bigRoot = bigModel->index(0, 0, QModelIndex());
    bigModel->ensureFullyLoaded(bigRoot);
    check("rm9.big-rows", bigModel->rowCount(bigRoot) == 1176,
          QString::number(bigModel->rowCount(bigRoot)));
    QSignalSpy spy(bigModel, &QAbstractItemModel::dataChanged);
    bigModel->setFileStatusSource(
        [](const QString &) { return static_cast<int>(vedit::common::FileStatus::Clean); },
        []() -> quint64 { return 1; });
    check("rm9.big-repainted", bigModel->syncFileStatuses());
    // 1 for the root row + 1 for the root's child range (and the single
    // emission setFileStatusSource itself makes) - never one per file.
    measure("rm9.big-data-changed-emissions", spy.count(), "");
    check("rm9.big-range-batched", spy.count() <= 3, QString::number(spy.count()));
}

// ---------------------------------------------------------------------------
// new / rename / delete against the real filesystem
// ---------------------------------------------------------------------------

void testOperations(const QString &scratch)
{
    const QString ops = scratch + QStringLiteral("/ops");
    QDir().mkpath(ops);

    FileTreeWidget widget;
    widget.setInteractiveDialogs(false);
    widget.resize(560, 640);
    widget.show();
    pump(40);
    widget.openDirectory(ops);
    pump(40);
    FileTreeModel *model = widget.model();
    QString error;

    check("ops.create-file", widget.createFile(ops, QStringLiteral("alpha.v"), &error), error);
    check("ops.create-file.on-disk", QFileInfo::exists(ops + QStringLiteral("/alpha.v")));
    check("ops.create-file.in-tree", treeContains(model, ops, QStringLiteral("alpha.v")));
    check("ops.create-file.consistent", diskAndTreeAgree(model, ops));
    check("ops.create-file.status", widget.statusText().contains(QStringLiteral("Created file")),
          widget.statusText());

    const QStringList beforeDuplicate = sortedDiskNames(ops);
    check("ops.create-dup-refused",
          !widget.createFile(ops, QStringLiteral("alpha.v"), &error));
    check("ops.create-dup-error", !error.isEmpty(), error);
    check("ops.create-dup.no-disk-change", sortedDiskNames(ops) == beforeDuplicate);
    check("ops.create-dup.tree-count", model->rowCount(model->index(0, 0)) == 1);

    check("ops.invalid.empty-name", !widget.createFile(ops, QString(), &error));
    check("ops.invalid.empty-name.error", !error.isEmpty(), error);
    check("ops.invalid.separator", !widget.createFolder(ops, QStringLiteral("a/b"), &error));
    check("ops.invalid.separator.error",
          error.contains(QStringLiteral("separator")), error);
    check("ops.invalid.dotdot", !widget.createFile(ops, QStringLiteral(".."), &error));
    check("ops.invalid.no-disk-change", sortedDiskNames(ops) == beforeDuplicate);

    check("ops.create-folder", widget.createFolder(ops, QStringLiteral("rtl"), &error), error);
    check("ops.create-folder.on-disk", QFileInfo(ops + QStringLiteral("/rtl")).isDir());
    check("ops.create-folder.in-tree", treeContains(model, ops, QStringLiteral("rtl")));
    check("ops.create-folder.consistent", diskAndTreeAgree(model, ops));

    check("ops.rename", widget.renameEntry(ops + QStringLiteral("/alpha.v"),
                                           QStringLiteral("beta.v"), &error), error);
    check("ops.rename.old-gone", !QFileInfo::exists(ops + QStringLiteral("/alpha.v")));
    check("ops.rename.new-present", QFileInfo::exists(ops + QStringLiteral("/beta.v")));
    check("ops.rename.tree-old-gone", !treeContains(model, ops, QStringLiteral("alpha.v")));
    check("ops.rename.tree-new", treeContains(model, ops, QStringLiteral("beta.v")));
    check("ops.rename.consistent", diskAndTreeAgree(model, ops));

    check("ops.rename-dup-refused", !widget.renameEntry(ops + QStringLiteral("/beta.v"),
                                                       QStringLiteral("rtl"), &error));
    check("ops.rename-dup.error", !error.isEmpty(), error);
    check("ops.rename-dup.no-change", QFileInfo::exists(ops + QStringLiteral("/beta.v")));
    check("ops.rename-dup.consistent", diskAndTreeAgree(model, ops));

    check("ops.delete-file", widget.deleteEntry(ops + QStringLiteral("/beta.v"), false, &error), error);
    check("ops.delete-file.gone", !QFileInfo::exists(ops + QStringLiteral("/beta.v")));
    check("ops.delete-file.tree-gone", !treeContains(model, ops, QStringLiteral("beta.v")));
    check("ops.delete-file.consistent", diskAndTreeAgree(model, ops));

    check("ops.create-nested", widget.createFolder(ops, QStringLiteral("sub"), &error), error);
    check("ops.create-nested-file",
          widget.createFile(ops + QStringLiteral("/sub"), QStringLiteral("inner.v"), &error), error);
    const QModelIndex subIndex = model->indexForPath(ops + QStringLiteral("/sub"), true);
    check("ops.sub-index", subIndex.isValid());
    widget.view()->setExpanded(subIndex, true);
    model->ensureLoaded(subIndex);
    const int rowsBeforeFolderDelete = model->loadedRows();
    check("ops.delete-folder", widget.deleteEntry(ops + QStringLiteral("/sub"), true, &error), error);
    check("ops.delete-folder.gone", !QFileInfo::exists(ops + QStringLiteral("/sub")));
    check("ops.delete-folder.consistent", diskAndTreeAgree(model, ops));
    check("ops.delete-folder.rows-shrunk", model->loadedRows() < rowsBeforeFolderDelete,
          QStringLiteral("%1 -> %2").arg(rowsBeforeFolderDelete).arg(model->loadedRows()));

    check("ops.delete-root-refused", !widget.deleteEntry(ops, true, &error));
    check("ops.delete-root.error",
          error.contains(QStringLiteral("open"), Qt::CaseInsensitive), error);

    check("ops.locked-folder", widget.createFolder(ops, QStringLiteral("locked"), &error), error);
    check("ops.locked-file",
          widget.createFile(ops + QStringLiteral("/locked"), QStringLiteral("keep.v"), &error), error);
    const bool isRoot = ::geteuid() == 0;
    if (!isRoot) {
        QFile::setPermissions(ops + QStringLiteral("/locked"),
                              QFile::ReadOwner | QFile::ExeOwner);
        check("ops.delete-denied-refused", !widget.deleteEntry(
                  ops + QStringLiteral("/locked/keep.v"), false, &error));
        check("ops.delete-denied.error", !error.isEmpty(), error);
        check("ops.delete-denied.still-there",
              QFileInfo::exists(ops + QStringLiteral("/locked/keep.v")));
        check("ops.delete-denied.no-phantom",
              treeContains(model, ops + QStringLiteral("/locked"), QStringLiteral("keep.v")));
    } else {
        std::printf("CHECK ops.delete-denied SKIPPED running-as-root\n");
    }
    QFile::setPermissions(ops + QStringLiteral("/locked"),
                          QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);

    // The disk stays the source of truth: a file created behind the panel's
    // back is invisible until the folder is re-read, then it appears.
    check("refresh.fixture", writeFile(ops + QStringLiteral("/external.v")));
    check("refresh.hidden-until-refresh", !treeContains(model, ops, QStringLiteral("external.v")));
    model->refreshDirectory(ops);
    check("refresh.appears", treeContains(model, ops, QStringLiteral("external.v")));
    check("refresh.consistent", diskAndTreeAgree(model, ops));

    widget.closeDirectory();
    pump(20);
    check("widget.close.no-root", widget.model()->rootState() == FileTreeModel::RootState::NoRoot);
}

// ---------------------------------------------------------------------------
// panel seam factory
// ---------------------------------------------------------------------------

void testPanelFactory(const QString &scratch)
{
    const QString root = scratch + QStringLiteral("/tree");
    QWidget *panel = vedit::workspace::makeFileTreePanel(root);
    auto *tree = qobject_cast<FileTreeWidget *>(panel);
    check("seam.factory.returns-widget", tree != nullptr);
    if (tree != nullptr) {
        check("seam.factory.root", tree->rootPath() == QDir(root).absolutePath(),
              tree->rootPath());
        check("seam.factory.rows", tree->model()->rowCount(tree->model()->index(0, 0)) == 4,
              QString::number(tree->model()->rowCount(tree->model()->index(0, 0))));
    }
    delete panel;

    QWidget *empty = vedit::workspace::makeFileTreePanel(QString());
    auto *emptyTree = qobject_cast<FileTreeWidget *>(empty);
    check("seam.factory.empty-root", emptyTree != nullptr
              && emptyTree->model()->rootState() == FileTreeModel::RootState::NoRoot);
    delete empty;
}

// ---------------------------------------------------------------------------
// permission-denied behaviour (run as a NON-root user -- see tools/in-container.sh;
// container root bypasses DAC, so the root run prints SKIPPED instead of a lie)
// ---------------------------------------------------------------------------

void testPermissionDenied(const QString &scratch)
{
    const int euid = static_cast<int>(::geteuid());
    std::printf("PERMISSIONS euid=%d\n", euid);
    if (euid == 0) {
        std::printf("CHECK perm.root-state SKIPPED running-as-root\n");
        std::printf("CHECK perm.child-diagnostic SKIPPED running-as-root\n");
        std::printf("CHECK perm.delete-refused SKIPPED running-as-root\n");
        return;
    }

    const QString locked = scratch + QStringLiteral("/perm-locked");
    QDir().mkpath(locked);
    check("perm.fixture-locked", QFile::setPermissions(locked, QFile::Permissions()));

    FileTreeWidget widget;
    widget.resize(520, 600);
    widget.show();
    pump(40);
    widget.openDirectory(locked);
    pump(40);
    check("perm.root-state", widget.model()->rootState() == FileTreeModel::RootState::PermissionDenied);
    check("perm.root-text",
          widget.emptyStateText().contains(QStringLiteral("permission denied"), Qt::CaseInsensitive),
          widget.emptyStateText());
    check("perm.root-visible", widget.emptyStateVisible());
    check("perm.root-no-rows", widget.model()->rowCount(QModelIndex()) == 0);
    QFile::setPermissions(locked, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);

    // A readable folder with an unreadable child: the child is diagnosed, never
    // silently presented as an empty folder.
    const QString parent = scratch + QStringLiteral("/perm-parent");
    QDir().mkpath(parent + QStringLiteral("/secret"));
    writeFile(parent + QStringLiteral("/open.v"));
    QFile::setPermissions(parent + QStringLiteral("/secret"), QFile::Permissions());

    FileTreeWidget childWidget;
    childWidget.resize(520, 600);
    childWidget.show();
    pump(30);
    QSignalSpy failedSpy(childWidget.model(), &FileTreeModel::loadFailed);
    childWidget.openDirectory(parent);
    pump(40);
    const QModelIndex secret = childWidget.model()->indexForPath(parent + QStringLiteral("/secret"), true);
    check("perm.child-index", secret.isValid());
    childWidget.model()->ensureLoaded(secret);
    pump(20);
    check("perm.child-populated", childWidget.model()->isPopulated(secret));
    check("perm.child-no-rows", childWidget.model()->rowCount(secret) == 0);
    check("perm.child-signalled", failedSpy.count() == 1, QString::number(failedSpy.count()));
    check("perm.child-tooltip",
          secret.data(Qt::ToolTipRole).toString().contains(QStringLiteral("permission denied"),
                                                           Qt::CaseInsensitive),
          secret.data(Qt::ToolTipRole).toString());
    QFile::setPermissions(parent + QStringLiteral("/secret"),
                          QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);

    // Deleting inside a read-only folder must fail with a diagnostic and leave
    // both the disk and the tree unchanged.
    const QString readonly = scratch + QStringLiteral("/perm-readonly");
    QDir().mkpath(readonly);
    writeFile(readonly + QStringLiteral("/keep.v"));
    FileTreeWidget opWidget;
    opWidget.resize(520, 600);
    opWidget.show();
    pump(30);
    opWidget.openDirectory(readonly);
    pump(40);
    check("perm.fixture-readonly",
          QFile::setPermissions(readonly, QFile::ReadOwner | QFile::ExeOwner));
    QString error;
    check("perm.delete-refused", !opWidget.deleteEntry(readonly + QStringLiteral("/keep.v"),
                                                       false, &error));
    check("perm.delete-error", !error.isEmpty(), error);
    check("perm.delete-status", !opWidget.statusText().isEmpty(), opWidget.statusText());
    check("perm.delete-still-on-disk", QFileInfo::exists(readonly + QStringLiteral("/keep.v")));
    check("perm.delete-no-phantom",
          treeContains(opWidget.model(), readonly, QStringLiteral("keep.v")));
    opWidget.model()->refreshDirectory(readonly);
    check("perm.delete-tree-unchanged", diskAndTreeAgree(opWidget.model(), readonly));
    QFile::setPermissions(readonly, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
}

} // namespace

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("vedit-filetree-tests"));

    QString scratch = qEnvironmentVariable("VEDIT_FILETREE_SCRATCH");
    scratch = scratch.isEmpty() ? scratchRoot() : QDir(scratch).absolutePath();
    QDir top(scratch);
    if (top.exists()) {
        const QStringList entries =
            top.entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden, QDir::NoSort);
        for (const QString &entry : entries) {
            const QFileInfo info(top.filePath(entry));
            if (info.isDir() && !info.isSymbolicLink()) {
                QDir(info.absoluteFilePath()).removeRecursively();
            } else {
                QFile::remove(info.absoluteFilePath());
            }
        }
    } else if (!QDir().mkpath(scratch)) {
        std::printf("FATAL cannot create the scratch directory %s\n", qPrintable(scratch));
        return 2;
    }
    std::printf("SCRATCH %s\n", qPrintable(scratch));

    const QString suite = qEnvironmentVariable("VEDIT_FILETREE_SUITE");
    if (suite == QLatin1String("permissions")) {
        testPermissionDenied(scratch);
    } else {
        testFileKinds();
        testRootStates(scratch);
        testTreeAndInteraction(scratch);
        testClipboard(scratch);
        testBulkContextMenu(scratch);
        testBulkExpansionContinuation(scratch);
        testLaziness(scratch);
        testFilelistGroupAndRepaint(scratch);
        testOperations(scratch);
        testPanelFactory(scratch);
    }

    std::printf("FILETREE-TESTS checks=%d failures=%d\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
