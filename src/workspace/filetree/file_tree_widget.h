#pragma once

// The file tree panel (lane: workspace, task T21): a dock widget that browses a
// folder, expands/collapses lazily, opens a file on double click, and performs
// New / Rename / Delete on the real filesystem with a diagnosable failure path.
//
// The widget is self-contained: it owns its model, its actions and its status
// line. The shell plugs it in through the panel seam (PanelRegistry id
// "file-tree"); the only signal it needs from the host is openFileRequested().

#include <QList>
#include <QPersistentModelIndex>
#include <QString>
#include <QStringList>
#include <QWidget>

#include <functional>

class QAction;
class QLabel;
class QMenu;
class QModelIndex;
class QStackedWidget;
class QTimer;
class QTreeView;

namespace vedit::workspace {

class FileStatusDotDelegate;
class FileTreeModel;

class FileTreeWidget final : public QWidget
{
    Q_OBJECT

public:
    explicit FileTreeWidget(QWidget *parent = nullptr);
    ~FileTreeWidget() override;

    // Opening a folder is the panel's "project" input; an empty path resets the
    // panel to its "no folder open" empty state.
    void openDirectory(const QString &path);
    void closeDirectory();
    QString rootPath() const;

    FileTreeModel *model() const;
    QTreeView *view() const;

    // item 10: install the merged-diagnostics status source (see
    // FileTreeModel::setFileStatusSource). The panel repaints the dots when the
    // revision moves, at most a few times a second.
    void setFileStatusSource(std::function<int(const QString &)> status,
                             std::function<quint64()> revision);
    /// The delegate that paints the dots (the self-test samples its geometry).
    FileStatusDotDelegate *statusDelegate() const;
    /// RM-9: the project's EXPANDED file set, plus a revision that moves when it
    /// changes. Files outside this tree's root are shown in the synthetic
    /// "From filelist" group (FileTreeModel::setFilelistFiles); the same 500 ms
    /// timer that repaints the dots re-reads the set only when the revision
    /// moved, so a big project is never re-scanned on a timer tick.
    void setProjectFilesSource(std::function<QStringList()> files,
                               std::function<quint64()> revision);

    // Operations, used both by the context menu and directly by the
    // demo and the tests. On failure `error` (when given) receives the same
    // one-line diagnostic the status line shows; nothing is changed on disk and
    // the tree is not touched.
    bool createFile(const QString &parentDirectory, const QString &name, QString *error = nullptr);
    bool createFolder(const QString &parentDirectory, const QString &name, QString *error = nullptr);
    bool renameEntry(const QString &path, const QString &newName, QString *error = nullptr);
    bool deleteEntry(const QString &path, bool recursive, QString *error = nullptr);

    QString statusText() const;
    QString emptyStateText() const; // "" when the panel is not showing an empty state
    bool emptyStateVisible() const;
    QStringList diagnostics() const;

    // Modal dialogs are what the real UI uses; tests and the screenshot demo
    // turn them off and call the operations with explicit names.
    void setInteractiveDialogs(bool enabled);
    bool interactiveDialogs() const;
    void setOpenFolderHandler(std::function<void()> handler);

    // Same behaviour as a double click, for callers that have an index instead
    // of a mouse event (the model view still handles the real double click).
    void activateIndex(const QModelIndex &index);
    QModelIndex currentIndex() const;
    void selectPath(const QString &path);
    void refreshMovedFile(const QString &oldPath, const QString &newPath);

    using ContextMenuExtension = std::function<void(QMenu &, const QString &, std::function<bool()>)>;
    void setContextMenuExtension(ContextMenuExtension extension);

signals:
    void openFileRequested(const QString &path);
    void compareFileRequested(const QString &path);
    void directoryOpened(const QString &path);
    void operationFailed(const QString &message);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void buildUi();
    void applyRootState();
    void setStatus(const QString &message, bool error = false);
    void reportFailure(const QString &error, const QString &detail);
    void refreshAfterOperation(const QString &directory, const QString &selectPath);
    QString targetDirectory() const;
    QString directoryForIndex(const QModelIndex &index) const;
    QString targetEntryPath() const;
    void copyFileToClipboard(const QModelIndex &index);
    void pasteFileFromClipboard(const QString &directory);

    void onOpenFolder();
    void onNewFile();
    void onNewFolder();
    void onRename();
    void onDelete();
    void onRefresh();
    void onExpandAll();
    void continueExpandAll();
    void stopExpandAll();
    void onCollapseAll();
    void onActivated(const QModelIndex &index);
    void onCurrentChanged(const QModelIndex &current, const QModelIndex &previous);
    void showKindForIndex(const QModelIndex &index);
    void populateContextMenu(QMenu &menu, const QPersistentModelIndex &hit);

    FileTreeModel *model_ = nullptr;
    QTreeView *view_ = nullptr;
    FileStatusDotDelegate *statusDelegate_ = nullptr;
    QTimer *statusTimer_ = nullptr;
    std::function<void()> openFolderHandler_;
    std::function<QStringList()> projectFilesSource_;
    std::function<quint64()> projectFilesRevisionSource_;
    quint64 projectFilesRevision_ = 0;
    struct ExpansionBranch {
        QPersistentModelIndex index;
        int nextRow = 0;
    };
    QList<ExpansionBranch> expandingBranches_;
    QTimer *expandTimer_ = nullptr;
    QStackedWidget *stack_ = nullptr;
    QWidget *treePage_ = nullptr;
    QWidget *emptyPage_ = nullptr;
    QLabel *hintLabel_ = nullptr;
    QLabel *emptyPageLabel_ = nullptr;
    QLabel *statusLabel_ = nullptr;
    QAction *openAction_ = nullptr;
    QAction *newFileAction_ = nullptr;
    QAction *newFolderAction_ = nullptr;
    QAction *renameAction_ = nullptr;
    QAction *deleteAction_ = nullptr;
    QAction *refreshAction_ = nullptr;
    ContextMenuExtension contextMenuExtension_;
    quint64 contextMenuEpoch_ = 0;
    bool interactive_ = true;
    QString emptyText_;
    bool emptyVisible_ = false;
    QStringList diagnostics_;
};

} // namespace vedit::workspace
