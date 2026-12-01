#include "vcs_integration.h"

#include "app_shell.h"
#include "command_registry.h"
#include "editor_area.h"
#include "editor_provider.h"
#include "file_compare.h"
#include "panel_registry.h"
#include "session_store.h"
#include "svn_workspaces.h"
#include "vcs_history.h"
#include "vcs_panel.h"
#include "vcs_source.h"
#include "vcs_toolchain.h"

#include <QAction>
#include <QCoreApplication>
#include <QDebug>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileInfo>
#include <QLabel>
#include <QDockWidget>
#include <QPlainTextEdit>
#include <QPointer>
#include <QRegularExpression>
#include <QStatusBar>
#include <QString>
#include <QTabWidget>
#include <QTimer>
#include <QVBoxLayout>

#include <memory>

namespace vedit::workspace {

namespace {

struct EditorSvnFile {
    QPointer<QWidget> view;
    QString absolutePath;
    QString root;
    QString relativePath;

    bool isActive(const vedit::app::ApplicationShell &shell) const
    {
        const auto *pane = shell.editorArea()->activePane();
        return view && pane && pane->editorWidget() == view && pane->currentFilePath() == absolutePath;
    }
};

EditorSvnFile activeSvnFile(const vedit::app::ApplicationShell &shell)
{
    const auto *pane = shell.editorArea()->activePane();
    if (!pane || !pane->editorWidget() || pane->currentFilePath().isEmpty()) { return {}; }
    const QString path = pane->currentFilePath();
    const QFileInfo file(path);
    if (!file.isFile() || file.isSymLink()) { return {}; }
    const QString canonical = file.canonicalFilePath();
    const QString root = svnWorkingCopyRoot(canonical);
    if (root.isEmpty()) { return {}; }
    return {pane->editorWidget(), path, root, QDir(root).relativeFilePath(canonical)};
}

// AC-1.1/AC-1.2 (batch 1): the ONE place a VCS panel is pointed at the workspace
// root. The panel's own API has setRoot() + refresh() as two steps (setRoot()
// only stores the string), so both go through here.
//
// The header widget shows backend / branch / revision — the ROOT itself is
// carried in its tooltip and in a probe-readable property, so a user hovering the
// header (and the acceptance probe reading it) can tell which working copy this
// snapshot describes after a folder switch.
void applyRoot(vcs::VcsPanel *panel, const QString &root)
{
    if (panel == nullptr) {
        return;
    }
    panel->setRoot(root.toStdString());
    if (auto *header = panel->findChild<QLabel *>(QStringLiteral("vcs-header"))) {
        header->setToolTip(root);
    }
    panel->setProperty("veditProjectRoot", root);
    if (qEnvironmentVariableIsSet("VEDIT_DEBUG")) {
        qInfo("vcs: root='%s'", root.isEmpty() ? "<none>" : qPrintable(root));
    }
    panel->refresh();
}

QString svnWorkingRoot(const QString &path)
{
    QDir parent(path);
    for (int depth = 0; depth < 64; ++depth) {
        if (parent.exists(QStringLiteral(".git"))) { return {}; }
        if (parent.exists(QStringLiteral(".svn/wc.db"))) { return parent.absolutePath(); }
        if (!parent.cdUp()) { break; }
    }
    return {};
}

QList<vedit::app::RevisionMark> revisionMarks(const std::string &patch)
{
    static const QRegularExpression hunk(QStringLiteral(R"(^@@ -\d+(?:,\d+)? \+(\d+)(?:,\d+)? @@)"));
    QList<vedit::app::RevisionMark> result;
    int line = 0;
    bool inHunk = false;
    for (const auto &text : QString::fromStdString(patch).split(u'\n')) {
        const auto header = hunk.match(text);
        if (header.hasMatch()) {
            line = header.captured(1).toInt() - 1;
            inHunk = true;
        } else if (inHunk && text.startsWith(u'+')) {
            result.append({line++, false});
        } else if (inHunk && text.startsWith(u'-')) {
            if (result.isEmpty() || result.back().line != line || !result.back().deletion) {
                result.append({line, true});
            }
        } else if (inHunk && text.startsWith(u' ')) {
            ++line;
        } else if (!text.startsWith(u'\\')) {
            inHunk = false;
        }
        if (result.size() == 1024) { break; }
    }
    return result;
}

class SvnGutter final : public QObject {
public:
    explicit SvnGutter(vedit::app::ApplicationShell &shell) : QObject(&shell), shell_(shell)
    {
        connect(&shell_, &vedit::app::ApplicationShell::fileOpened, this, [this](const QString &path) { refresh(path); });
        connect(&shell_, &vedit::app::ApplicationShell::projectRootChanged, this, [this] {
            ++epoch_;
            for (auto *pane : shell_.editorArea()->panes()) {
                for (int index = 0; index < pane->tabCount(); ++index) {
                    pane->provider()->setRevisionMarks(pane->tabEditorWidget(index), {});
                }
            }
            QTimer::singleShot(0, this, [this] { refresh(); });
        });
    }

    void setWorkspaces(SvnWorkspaces *workspaces) { workspaces_ = workspaces; }

    void clearClosedMarks()
    {
        if (!workspaces_) { return; }
        for (auto *pane : shell_.editorArea()->panes()) {
            for (int index = 0; index < pane->tabCount(); ++index) {
                if (workspaces_->isClosed(svnWorkingCopyRoot(pane->tabFilePath(index)))) {
                    pane->provider()->setRevisionMarks(pane->tabEditorWidget(index), {});
                }
            }
        }
    }

    void refresh(const QString &opened = {})
    {
        auto *pane = shell_.editorArea()->activePane();
        if (!pane) { return; }
        const QString path = opened.isEmpty() ? pane->currentFilePath() : opened;
        if (path.isEmpty() || shell_.projectRoot().isEmpty()) { return; }
        const QString project = QFileInfo(shell_.projectRoot()).canonicalFilePath();
        const QString full = QFileInfo(path).canonicalFilePath();
        if (project.isEmpty() || !full.startsWith(project + u'/')) { return; }
        const QString working = svnWorkingCopyRoot(full);
        if (working.isEmpty() || (workspaces_ && workspaces_->isClosed(working))) { return; }
        const QString relative = QDir(working).relativeFilePath(full);
        vcs::HistoryRequest request;
        request.kind = vcs::HistoryKind::SvnPatch;
        request.root = working.toStdString();
        request.paths = {relative.toStdString()};
        const auto epoch = epoch_;
        const auto sequence = ++sequence_;
        latest_.insert(path, sequence);
        source_.requestHistory(request, [this, path, working, epoch, sequence](vcs::HistoryData data) {
            if (epoch != epoch_ || latest_.value(path) != sequence) { return; }
            latest_.remove(path);
            if (workspaces_ && workspaces_->isClosed(working)) { return; }
            const auto marks = data.error ? QList<vedit::app::RevisionMark>{} : revisionMarks(data.patch);
            for (auto *pane : shell_.editorArea()->panes()) {
                for (int index = 0; index < pane->tabCount(); ++index) {
                    auto *editor = pane->tabEditorWidget(index);
                    if (pane->tabFilePath(index) == path && !pane->provider()->isModified(editor)) {
                        pane->provider()->setRevisionMarks(editor, marks);
                    }
                }
            }
        });
    }

private:
    vedit::app::ApplicationShell &shell_;
    QPointer<SvnWorkspaces> workspaces_;
    vcs::FfiVcsSource source_;
    QHash<QString, quint64> latest_;
    quint64 epoch_ = 0;
    quint64 sequence_ = 0;
};

class VcsTabs final : public QTabWidget {
public:
    VcsTabs()
    {
        setUsesScrollButtons(true);
        setElideMode(Qt::ElideRight);
        connect(this, &QTabWidget::currentChanged, this, [this] { ++epoch_; });
    }

    QSize minimumSizeHint() const override
    {
        return QSize(120, 110);
    }

    template<class Panel>
    std::function<bool()> selectionGuard(Panel *panel, bool (Panel::*current)() const = nullptr)
    {
        return [tabs = QPointer(this), panel = QPointer(panel), tabEpoch = epoch_,
                selection = panel->svnSelectionEpoch(), current] {
            return tabs && panel && tabs->epoch_ == tabEpoch && panel->svnSelectionEpoch() == selection
                && (!current || (panel.data()->*current)());
        };
    }

protected:
    void hideEvent(QHideEvent *event) override
    {
        ++epoch_;
        QTabWidget::hideEvent(event);
    }

private:
    quint64 epoch_ = 0;
};

class SvnComparisonLoader final : public QObject {
    Q_DECLARE_TR_FUNCTIONS(SvnComparison)

    static constexpr int kDeleted = 3;
    static constexpr int kUnversioned = 7;

public:
    explicit SvnComparisonLoader(vedit::app::ApplicationShell &shell)
        : QObject(&shell), shell_(shell)
    {
        connect(&shell_, &vedit::app::ApplicationShell::projectRootChanged, this,
                [this](const QString &) { ++generation_; });
        connect(&shell_, &vedit::app::ApplicationShell::activeEditorChanged, this,
                [this] { ++editorEpoch_; });
    }

    void setWorkbenchRoot(const QString &root)
    {
        if (workbenchRoot_ != root) {
            workbenchRoot_ = root;
            ++generation_;
        }
    }

    void compareEditorWithBase(const EditorSvnFile &file)
    {
        const auto epoch = editorEpoch_;
        start(file.root, file.relativePath, {{vcs::SvnRevisionKind::Base, 0}}, vcs::kDefaultSvnPeg, true,
              [this, file, epoch] { return editorEpoch_ == epoch && file.isActive(shell_); }, file);
    }

    void start(QString root, QString path, QList<vcs::SvnRevision> revisions, quint64 peg, bool workingCopy,
               std::function<bool()> selectionStillCurrent, EditorSvnFile editor = {}, int workingChangeKind = 0)
    {
        if (root.isEmpty() || path.isEmpty() || revisions.isEmpty()) {
            return;
        }
        auto request = std::make_shared<Request>();
        request->root = std::move(root);
        request->path = std::move(path);
        request->revisions = std::move(revisions);
        request->peg = peg;
        request->selectionStillCurrent = std::move(selectionStillCurrent);
        request->generation = ++generation_;
        request->workingCopy = workingCopy;
        request->workingChangeKind = workingChangeKind;
        request->editor = std::move(editor);
        shell_.statusBar()->showMessage(tr("Reading SVN revisions…"), 5000);
        if (workingCopy && workingChangeKind == kUnversioned && request->revisions.front().kind == vcs::SvnRevisionKind::Base) {
            request->snapshots.append({{}, snapshotLabel(request->path, request->revisions.front()), {}, true, request->path});
            showComparison(*request);
        } else if (workingCopy) {
            fetch(request);
        } else if (request->revisions.size() == 2) {
            fetch(request);
        } else {
            const auto before = request->revisions.front();
            auto spec = specification(*request, vcs::HistoryKind::SvnPrevious, before);
            source_.requestHistory(spec, [this, request](vcs::HistoryData data) {
                if (!accept(*request, data)) {
                    return;
                }
                const quint64 previous = data.commits.empty() ? 0 :
                    QString::fromStdString(data.commits.front().hash).toULongLong();
                request->revisions.prepend({vcs::SvnRevisionKind::Number, previous});
                fetch(request);
            });
        }
    }

    void openSnapshot(const QString &root, const QString &path, vcs::SvnRevision revision, quint64 peg, std::function<bool()> selected)
    {
        if (root.isEmpty()) { return; }
        auto request = std::make_shared<Request>();
        request->root = root;
        request->path = path;
        request->peg = peg;
        request->generation = ++generation_;
        request->selectionStillCurrent = std::move(selected);
        const auto spec = specification(*request, vcs::HistoryKind::SvnSnapshot, revision);
        shell_.statusBar()->showMessage(tr("Reading SVN revisions…"), 5000);
        source_.requestHistory(spec, [this, request, revision](vcs::HistoryData data) {
            if (!accept(*request, data)) { return; }
            shell_.statusBar()->clearMessage();
            showSnapshot(*request, revision, data);
        });
    }

    void openRemote(const QString &root, const QString &url, const QString &path, quint64 number,
                    bool deleted, bool compare, std::function<bool()> selected)
    {
        auto request = std::make_shared<Request>();
        request->root = root;
        request->url = url;
        request->path = path;
        request->peg = deleted && number > 0 ? number - 1 : number;
        request->generation = ++generation_;
        request->selectionStillCurrent = std::move(selected);
        const vcs::SvnRevision revision{vcs::SvnRevisionKind::Number, number};
        const auto kind = compare ? vcs::HistoryKind::SvnRemotePrevious : vcs::HistoryKind::SvnRemoteSnapshot;
        shell_.statusBar()->showMessage(tr("Reading SVN revisions…"), 5000);
        source_.requestHistory(specification(*request, kind, revision), [this, request, revision, compare](vcs::HistoryData data) {
            if (!accept(*request, data)) { return; }
            if (compare) {
                const auto previous = QString::fromStdString(data.hash).toULongLong();
                request->revisions = {{vcs::SvnRevisionKind::Number, previous}, revision};
                fetch(request);
            } else {
                showSnapshot(*request, revision, data);
            }
        });
    }

    void compareProjectFile(const QString &root, const QString &url, const vcs::FileStat &file, quint64 revision,
                            const QString &workingPath, vcs::VcsHistoryPanel::SvnCompareTarget target,
                            std::function<bool()> selected)
    {
        using Target = vcs::VcsHistoryPanel::SvnCompareTarget;
        if (revision == 0) { return; }
        auto request = std::make_shared<Request>();
        request->root = root;
        request->url = url;
        request->path = QString::fromStdString(file.path);
        request->selectionStillCurrent = std::move(selected);
        request->generation = ++generation_;
        if (target != Target::BeforeChange) {
            if (workingPath.isEmpty() || !QFileInfo(root).isDir() || svnWorkingCopyRoot(root).isEmpty()) {
                shell_.statusBar()->showMessage(tr("The working file is outside the SVN working copy or is not a regular file."), 8000);
                return;
            }
            request->workingCopy = target == Target::CurrentFile;
            request->projectWorkingPath = workingPath;
            request->revisions = {{vcs::SvnRevisionKind::Number, revision}};
            request->projectPaths = {file.svnAction == 'D' ? QString() : request->path};
            if (target == Target::Base) { request->revisions.append({vcs::SvnRevisionKind::Base, 0}); }
            shell_.statusBar()->showMessage(tr("Reading SVN revisions…"), 5000);
            fetch(request);
            return;
        }

        const bool copied = !file.svnCopyFromPath.empty();
        const quint64 previous = copied ? file.svnCopyFromRevision : revision - 1;
        request->revisions = {{vcs::SvnRevisionKind::Number, previous}, {vcs::SvnRevisionKind::Number, revision}};
        const QString left = copied ? QString::fromStdString(file.svnCopyFromPath)
                                    : file.svnAction == 'A' ? QString() : request->path;
        request->projectPaths = {left, file.svnAction == 'D' ? QString() : request->path};
        shell_.statusBar()->showMessage(tr("Reading SVN revisions…"), 5000);
        fetch(request);
    }

private:
    struct Request {
        QString root;
        QString url;
        QString path;
        QString projectWorkingPath;
        EditorSvnFile editor;
        QList<QString> projectPaths;
        QList<vcs::SvnRevision> revisions;
        QList<vedit::app::CompareInput> snapshots;
        std::function<bool()> selectionStillCurrent;
        quint64 generation = 0;
        quint64 peg = vcs::kDefaultSvnPeg;
        bool workingCopy = false;
        int workingChangeKind = 0;
    };

    static vcs::HistoryRequest specification(const Request &request, vcs::HistoryKind kind, vcs::SvnRevision revision)
    {
        vcs::HistoryRequest spec;
        spec.kind = kind;
        spec.root = request.root.toStdString();
        spec.path = request.path.toStdString();
        spec.url = request.url.toStdString();
        spec.revision = revision;
        spec.peg = request.peg;
        return spec;
    }

    static QString revisionName(vcs::SvnRevision revision)
    {
        switch (revision.kind) {
        case vcs::SvnRevisionKind::Base: return QStringLiteral("BASE");
        case vcs::SvnRevisionKind::Head: return QStringLiteral("HEAD");
        case vcs::SvnRevisionKind::Number: return QStringLiteral("r%1").arg(revision.number);
        }
        return {};
    }

    static QString snapshotLabel(const QString &path, vcs::SvnRevision revision)
    {
        return QStringLiteral("%1 · %2").arg(path, revisionName(revision));
    }

    bool accept(const Request &request, const vcs::HistoryData &data)
    {
        if (request.generation != generation_) {
            return false;
        }
        if (request.selectionStillCurrent && !request.selectionStillCurrent()) {
            if (shell_.statusBar()->currentMessage() == tr("Reading SVN revisions…")) {
                shell_.statusBar()->clearMessage();
            }
            return false;
        }
        if (data.error) {
            shell_.statusBar()->showMessage(tr("Cannot read SVN comparison: %1").arg(QString::fromStdString(data.note)), 12000);
            return false;
        }
        return true;
    }

    void showSnapshot(const Request &request, vcs::SvnRevision revision, const vcs::HistoryData &data)
    {
            auto *dialog = new QDialog(&shell_);
            dialog->setAttribute(Qt::WA_DeleteOnClose);
            dialog->setWindowTitle(tr("%1 at %2").arg(request.path, revisionName(revision)));
            auto *layout = new QVBoxLayout(dialog);
            auto *text = new QPlainTextEdit(dialog);
            text->setReadOnly(true);
            text->setPlainText(data.snapshotMissing ? tr("This file did not exist at that revision.")
                                                     : QString::fromStdString(data.patch));
            layout->addWidget(text);
            auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, dialog);
            connect(buttons, &QDialogButtonBox::rejected, dialog, &QDialog::close);
            layout->addWidget(buttons);
            dialog->resize(800, 560);
            dialog->show();
    }

    void fetch(const std::shared_ptr<Request> &request)
    {
        const auto index = request->snapshots.size();
        const auto revision = request->revisions.at(index);
        const bool projectBase = revision.kind == vcs::SvnRevisionKind::Base && !request->projectWorkingPath.isEmpty();
        const auto kind = request->url.isEmpty() || projectBase ? vcs::HistoryKind::SvnSnapshot : vcs::HistoryKind::SvnRemoteSnapshot;
        auto spec = specification(*request, kind, revision);
        QString label = snapshotLabel(request->path, revision);
        if (projectBase) {
            spec.path = QDir(request->root).absoluteFilePath(request->projectWorkingPath).toStdString();
            label = snapshotLabel(request->projectWorkingPath, revision);
        } else if (!request->projectPaths.isEmpty()) {
            const QString &repositoryPath = request->projectPaths.at(index);
            if (repositoryPath.isEmpty()) {
                appendSnapshot(request, {{}, label, {}, true, request->path});
                return;
            }
            spec.path = repositoryPath.toStdString();
            spec.peg = revision.number;
            label = snapshotLabel(repositoryPath, revision);
        } else if (request->workingCopy && revision.kind == vcs::SvnRevisionKind::Base) {
            spec.path = QDir(request->root).absoluteFilePath(request->path).toStdString();
        }
        source_.requestHistory(spec, [this, request, revision, label](vcs::HistoryData data) {
            if (!accept(*request, data)) {
                return;
            }
            if (data.snapshotMissing && revision.kind == vcs::SvnRevisionKind::Base) {
                if (request->revisions.size() == 2 || !request->editor.absolutePath.isEmpty()) {
                    shell_.statusBar()->showMessage(tr("This working-copy path has no readable SVN BASE revision."), 8000);
                    return;
                }
            }
            appendSnapshot(request, {{}, label, QByteArray::fromStdString(data.patch), data.snapshotMissing, request->path});
        });
    }

    void appendSnapshot(const std::shared_ptr<Request> &request, vedit::app::CompareInput snapshot)
    {
        request->snapshots.append(std::move(snapshot));
        if (request->snapshots.size() < request->revisions.size()) {
            fetch(request);
        } else {
            showComparison(*request);
        }
    }

    void showComparison(Request &request)
    {
        if (request.workingCopy) {
            const QString repository = QFileInfo(svnWorkingCopyRoot(request.root)).canonicalFilePath();
            const bool projectFile = !request.projectWorkingPath.isEmpty();
            const QString base = projectFile ? QFileInfo(request.root).canonicalFilePath() : repository;
            const QString relative = projectFile ? request.projectWorkingPath : request.path;
            const QString path = QDir::cleanPath(QDir(base).absoluteFilePath(relative));
            const QFileInfo info(path);
            const bool exists = info.exists();
            QString parent = info.absolutePath();
            while (parent.startsWith(base + u'/') && !QFileInfo::exists(parent) && !QFileInfo(parent).isSymLink()) {
                parent = QFileInfo(parent).absolutePath();
            }
            if (repository.isEmpty() || base.isEmpty() || !path.startsWith(base + u'/') || info.isSymLink() ||
                QFileInfo(parent).canonicalFilePath() != parent || svnWorkingCopyRoot(parent) != repository ||
                (exists && (!info.isFile() || info.canonicalFilePath() != path))) {
                shell_.statusBar()->showMessage(tr("The working file is outside the SVN working copy or is not a regular file."), 8000);
                return;
            }
            const bool missing = !exists || request.workingChangeKind == kDeleted;
            auto working = vedit::app::CompareInput{missing ? QString() : path, tr("%1 · Working Copy").arg(relative),
                                                   {}, missing, relative, request.editor.view};
            if (missing && projectFile) {
                for (auto *pane : shell_.editorArea()->panes()) {
                    const int tab = pane->tabIndexForPath(path);
                    if (tab < 0) { continue; }
                    if (auto *view = pane->tabEditorWidget(tab)) {
                        working.label = tr("%1 · Editor Buffer").arg(relative);
                        working.snapshot = pane->provider()->comparisonText(view).toUtf8();
                        working.missing = false;
                        break;
                    }
                }
            }
            request.snapshots.append(std::move(working));
        }
        shell_.statusBar()->clearMessage();
        vedit::app::showFileComparison(shell_, request.snapshots.at(0), request.snapshots.at(1));
    }

    vedit::app::ApplicationShell &shell_;
    vcs::FfiVcsSource source_;
    QString workbenchRoot_;
    quint64 generation_ = 0;
    quint64 editorEpoch_ = 0;
};

} // namespace

QString svnWorkingCopyRoot(const QString &path)
{
    return path.isEmpty() ? QString() : svnWorkingRoot(QFileInfo(path).isDir() ? path : QFileInfo(path).absolutePath());
}

void installVcs(vedit::app::ApplicationShell &shell, const IntegrationOptions &options)
{
    if (shell.panels() == nullptr) {
        return;
    }
    const QString workingCopiesFile = options.stateDir.isEmpty()
        ? QString() : QDir(options.stateDir).filePath(QStringLiteral("svn-working-copies.ini"));
    // Batch 6a (rev3): the lane's init is the observable point for the bundled
    // VCS toolchain — one `VCS-TOOLCHAIN ...` line, printed once per process
    // (the panel factory reuses the cached values for its properties).
    (void)vcs::reportToolchainOnce();
    // The root is read from the shell INSIDE the factory (never captured): the
    // shell resolves the persisted session root before the lanes install, and a
    // dock re-inserted after a runtime switch must start at the NEW root.
    // Batch 4b: the dock carries two tabs — the working tree (batch 3b/4a) and the
    // history view (commit list / detail / file history / blame / comparison).
    // Both are pointed at the same workspace root and both read asynchronously.
    auto *gutter = new SvnGutter(shell);
    auto *comparison = new SvnComparisonLoader(shell);
    const auto factory = [&shell, gutter, comparison, workingCopiesFile]() {
        auto *tabs = new VcsTabs();
        tabs->setObjectName(QStringLiteral("vcs-tabs"));
        auto *panel = new vcs::VcsPanel(tabs);
        QObject::connect(panel, &vcs::VcsPanel::svnStatusReady, gutter, [gutter] { gutter->refresh(); });
        auto *history = new vcs::VcsHistoryPanel(tabs);
        auto *projectHistory = new vcs::VcsHistoryPanel(tabs, vcs::VcsHistoryPanel::Scope::SvnProject);
        history->setSource(std::make_unique<vcs::FfiVcsSource>(), true);
        projectHistory->setSource(std::make_unique<vcs::FfiVcsSource>(), true);
        QObject::connect(projectHistory, &vcs::VcsHistoryPanel::svnProjectComparisonRequested, comparison,
                         [comparison, tabs, projectHistory](const QString &url, const vcs::FileStat &file, quint64 revision,
                                                            const QString &workingPath, vcs::VcsHistoryPanel::SvnCompareTarget target) {
                             comparison->compareProjectFile(QString::fromStdString(projectHistory->root()), url, file, revision,
                                                            workingPath, target, tabs->selectionGuard(projectHistory));
                         });
        history->setSavedRepositoriesFile(QFileInfo(shell.sessionStore()->path()).dir().filePath(QStringLiteral("svn-repositories.json")));
        const auto updateFileHistory = [&shell, panel, history] {
            const auto file = activeSvnFile(shell);
            const bool follow = file.view || !svnWorkingCopyRoot(QString::fromStdString(panel->root())).isEmpty()
                || !svnWorkingCopyRoot(shell.projectRoot()).isEmpty();
            std::function<bool()> isActive;
            if (file.view) { isActive = [&shell, file] { return file.isActive(shell); }; }
            return history->followActiveSvnFile(follow, file.root.toStdString(), file.relativePath, std::move(isActive));
        };
        QObject::connect(&shell, &vedit::app::ApplicationShell::activeEditorChanged, history, updateFileHistory);
        QObject::connect(panel, &vcs::VcsPanel::svnWorkingComparisonRequested, comparison,
                         [comparison, tabs, panel](const QString &path, vcs::SvnRevision revision) {
                             comparison->start(QString::fromStdString(panel->root()), path, {revision}, vcs::kDefaultSvnPeg, true,
                                               tabs->selectionGuard(panel, &vcs::VcsPanel::svnSelectionCurrent),
                                               {}, panel->svnChangeKind(path));
                         });
        QObject::connect(history, &vcs::VcsHistoryPanel::svnSnapshotRequested, comparison,
                         [comparison, tabs, history](const QString &path, quint64 revision, quint64 peg) {
                             comparison->openSnapshot(QString::fromStdString(history->root()), path,
                                                      {vcs::SvnRevisionKind::Number, revision}, peg,
                                                      tabs->selectionGuard(history, &vcs::VcsHistoryPanel::editorFileHistoryCurrent));
                         });
        QObject::connect(panel, &vcs::VcsPanel::svnWorkingSnapshotRequested, comparison,
                         [comparison, tabs, panel](const QString &path, vcs::SvnRevision revision) {
                             comparison->openSnapshot(QString::fromStdString(panel->root()), path, revision,
                                                      vcs::kDefaultSvnPeg, tabs->selectionGuard(panel));
                         });
        QObject::connect(history, &vcs::VcsHistoryPanel::svnBaseComparisonRequested, comparison,
                         [comparison, tabs, history](const QString &path, quint64 revision, quint64 peg) {
                             comparison->start(QString::fromStdString(history->root()), path,
                                               {{vcs::SvnRevisionKind::Number, revision}, {vcs::SvnRevisionKind::Base, 0}},
                                               peg, false, tabs->selectionGuard(history, &vcs::VcsHistoryPanel::editorFileHistoryCurrent));
                         });
        QObject::connect(history, &vcs::VcsHistoryPanel::svnRemoteFileRequested, comparison,
                         [comparison, tabs, history](const QString &url, const QString &path, quint64 revision, bool deleted, bool compare) {
                             comparison->openRemote(QString::fromStdString(history->root()), url, path, revision, deleted, compare,
                                                    tabs->selectionGuard(history));
                         });
        QObject::connect(history, &vcs::VcsHistoryPanel::svnComparisonRequested, comparison,
                         [&shell, comparison, tabs, history](const QString &path, const QList<quint64> &selected, quint64 peg, bool workingCopy) {
                             if (!history->editorFileHistoryCurrent()) { return; }
                             const QString root = QString::fromStdString(history->root());
                             EditorSvnFile editor;
                             if (workingCopy && history->hasEditorFileHistory()) {
                                 editor = activeSvnFile(shell);
                                 if (editor.root != root || editor.relativePath != path) { return; }
                             }
                             QList<vcs::SvnRevision> revisions;
                             for (const quint64 revision : selected) {
                                 revisions.append({vcs::SvnRevisionKind::Number, revision});
                             }
                             comparison->start(root, path, revisions, peg, workingCopy,
                                               tabs->selectionGuard(history, &vcs::VcsHistoryPanel::editorFileHistoryCurrent),
                                               std::move(editor));
                         });
        const auto openWorkingFile = [&shell](const QString &root, const QString &path) {
            const QString full = QFileInfo(QDir(root).absoluteFilePath(path)).canonicalFilePath();
            if (root.isEmpty() || !full.startsWith(root + u'/') || !QFileInfo(full).isFile()) {
                shell.statusBar()->showMessage(vcs::VcsPanel::tr("The working file is unavailable."), 8000);
                return false;
            }
            QString error;
            if (shell.editorArea()->activePane()->openFile(full, &error)) { return true; }
            shell.statusBar()->showMessage(error, 8000);
            return false;
        };
        QObject::connect(panel, &vcs::VcsPanel::svnFileHistoryRequested, history,
                         [tabs, panel, history, openWorkingFile](const QString &path, const std::function<bool()> &stillCurrent) {
                             if ((stillCurrent && !stillCurrent()) || !openWorkingFile(QString::fromStdString(panel->root()), path)) { return; }
                             tabs->setCurrentWidget(history);
                         });
        QObject::connect(panel, &vcs::VcsPanel::svnOpenFileRequested, panel, [panel, openWorkingFile](const QString &path) {
            openWorkingFile(QString::fromStdString(panel->root()), path);
        });
        QObject::connect(history, &vcs::VcsHistoryPanel::svnWorkingFileRequested, history, [history, openWorkingFile](const QString &path) {
            openWorkingFile(QString::fromStdString(history->root()), path);
        });
        QObject::connect(panel, &vcs::VcsPanel::svnOpenCheckoutRequested, &shell,
                         [&shell](const QString &path) { shell.setProjectRoot(path); });
        tabs->addTab(panel, QCoreApplication::translate("VEdit", "Working tree"));
        tabs->addTab(history, QCoreApplication::translate("VEdit", "History"));
        const int projectIndex = tabs->addTab(projectHistory, QCoreApplication::translate("VEdit", "Project History"));
        auto *workspaces = new SvnWorkspaces(*panel, workingCopiesFile,
            [&shell, tabs, projectIndex, projectHistory, panel, history, gutter, comparison, updateFileHistory](const QString &root) {
            comparison->setWorkbenchRoot(root);
            history->setRoot(root.toStdString());
            const QString working = svnWorkingCopyRoot(root);
            const QString project = QFileInfo(shell.projectRoot()).canonicalFilePath();
            const QString projectRoot = !working.isEmpty() && svnWorkingCopyRoot(project) == working ? project : working;
            projectHistory->setRoot(projectRoot.toStdString());
            tabs->setTabVisible(projectIndex, !projectRoot.isEmpty());
            if (!projectRoot.isEmpty() && projectHistory->isVisible()) { projectHistory->refresh(); }
            applyRoot(panel, root);
            if (!updateFileHistory() && !root.isEmpty() && history->isVisible()) { history->refresh(); }
            if (root.isEmpty()) { gutter->clearClosedMarks(); }
        }, [panel] { panel->refreshSvnRemote(false); }, std::make_unique<vcs::FfiVcsSource>());
        gutter->setWorkspaces(workspaces);
        const auto setProject = [workspaces](const QString &root) {
            workspaces->setProject(root, svnWorkingCopyRoot(root));
        };
        setProject(shell.projectRoot());
        panel->setSource(std::make_unique<vcs::FfiVcsSource>());
        QObject::connect(&shell, &vedit::app::ApplicationShell::projectRootChanged, panel, setProject);
        QObject::connect(&shell, &vedit::app::ApplicationShell::projectRootChanged, history, updateFileHistory);
        QObject::connect(tabs, &QTabWidget::currentChanged, history, [tabs, history, projectHistory, updateFileHistory, wasProject = false](int) mutable {
            const bool isProject = tabs->currentWidget() == projectHistory;
            if (wasProject && !isProject) { projectHistory->leaveProjectHistory(); }
            wasProject = isProject;
            if (tabs->currentWidget() == history && !updateFileHistory()) { history->refresh(); }
            if (isProject) { projectHistory->refresh(); }
        });
        // Batch 6a (rev3): the chosen VCS toolchain is probe-visible. The line
        // itself is printed once by the lane; here it becomes a property so an
        // acceptance probe can assert `source=bundled` and the versions.
        const vcs::ToolchainStatus &toolchain = vcs::reportToolchainOnce();
        for (QWidget *widget : {static_cast<QWidget *>(tabs), static_cast<QWidget *>(panel), static_cast<QWidget *>(history)}) {
            // Batch 7: one shared helper — the lane asserts the SAME properties.
            vcs::applyToolchainProperties(widget, toolchain);
        }
        return tabs;
    };
    const auto vcsId = QStringLiteral("vcs");
    shell.panels()->setFactory(vcsId, factory);
    const auto addEditorAction = [&shell](const QString &id, const QString &label, int order) {
        vedit::app::CommandSpec spec;
        spec.id = id;
        spec.text = label;
        spec.menu = QStringLiteral("file");
        spec.order = order;
        auto *action = shell.commands()->add(std::move(spec));
        const auto update = [&shell, action] { action->setEnabled(bool(activeSvnFile(shell).view)); };
        QObject::connect(&shell, &vedit::app::ApplicationShell::activeEditorChanged, action, update);
        update();
    };
    const auto historyId = QStringLiteral("file.svn-history");
    const auto baseId = QStringLiteral("file.svn-compare-base");
    addEditorAction(historyId, vcs::VcsPanel::tr("Current File: SVN History"), 32);
    addEditorAction(baseId, vcs::VcsPanel::tr("Current File: Compare With SVN BASE"), 33);
    shell.commands()->setHandler(historyId, [&shell, vcsId] {
        const auto file = activeSvnFile(shell);
        if (!file.view) { return; }
        shell.panels()->showPanel(vcsId, &shell);
        auto *dock = shell.panels()->dock(vcsId);
        if (!dock) { return; }
        auto *tabs = dynamic_cast<VcsTabs *>(dock->findChild<QTabWidget *>(QStringLiteral("vcs-tabs")));
        auto *history = dock->findChild<vcs::VcsHistoryPanel *>(QStringLiteral("vcs-history-panel"));
        if (!tabs || !history || !file.isActive(shell)) { return; }
        if (tabs->currentWidget() != history) { tabs->setCurrentWidget(history); }
        else { history->refresh(); }
    });
    shell.commands()->setHandler(baseId, [&shell, comparison] {
        const auto file = activeSvnFile(shell);
        if (file.view) { comparison->compareEditorWithBase(file); }
    });
    const QString checkoutId = QStringLiteral("file.svn-checkout");
    vedit::app::CommandSpec checkout;
    checkout.id = checkoutId;
    checkout.text = vcs::VcsPanel::tr("Check Out SVN Repository…");
    checkout.menu = QStringLiteral("file");
    checkout.order = 34;
    shell.commands()->add(std::move(checkout));
    shell.commands()->setHandler(checkoutId, [&shell] {
        const auto id = QStringLiteral("vcs");
        shell.panels()->showPanel(id, &shell);
        if (auto *dock = shell.panels()->dock(id)) {
            if (auto *panel = dock->findChild<vcs::VcsPanel *>()) { panel->promptSvnCheckout(); }
        }
    });

    if (qEnvironmentVariableIsSet("VEDIT_DEBUG")) {
        qInfo("vcs: installVcs projectRoot='%s'", qPrintable(shell.projectRoot()));
    }
}

} // namespace vedit::workspace
