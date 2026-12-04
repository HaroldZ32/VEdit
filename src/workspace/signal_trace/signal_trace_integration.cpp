#include "signal_trace_integration.h"
#include "trace_dialog.h"

#include "../project/language_registry.h"
#include "../project/project_integration.h"
#include "../project/project_model.h"
#include "app_shell.h"
#include "command_registry.h"
#include "editor_area.h"

#include <KTextEditor/Document>
#include <KTextEditor/View>
#include <QAction>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDialog>
#include <QDir>
#include <QDynamicPropertyChangeEvent>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QPointer>
#include <QStatusBar>
#include <QTimer>
#include <QTreeWidget>
#include <QUrl>
#include <vd_ffi.h>

#include <array>
#include <cstdint>
#include <tuple>
#include <utility>

namespace vedit::workspace {
namespace {
constexpr qsizetype kWatchLimit = 4000;
constexpr auto kSlangProperty = "vedit.diagnostics.toolchainSlang";

struct Inputs {
    QStringList filelists;
    QStringList files;
    QStringList includes;
    QStringList defines;
    QStringList libFiles;
    QStringList libDirs;
    QString top;

    bool operator!=(const Inputs &other) const
    {
        return std::tie(filelists, files, includes, defines, libFiles, libDirs, top)
            != std::tie(other.filelists, other.files, other.includes, other.defines,
                        other.libFiles, other.libDirs, other.top);
    }
};

struct Command {
    const char *id;
    const char *label;
    const char *shortcut;
    bool driver;
    bool full;
};

constexpr std::array<Command, 4> kCommands{{
    {"signal.trace.driver", QT_TRANSLATE_NOOP("VEdit", "Trace Driver"), "F7", true, false},
    {"signal.trace.load", QT_TRANSLATE_NOOP("VEdit", "Trace Load"), "F9", false, false},
    {"signal.trace.driver.chain", QT_TRANSLATE_NOOP("VEdit", "Show Driver Chain"), "Shift+F7", true, true},
    {"signal.trace.load.chain", QT_TRANSLATE_NOOP("VEdit", "Show Load Chain"), "Shift+F9", false, true},
}};

class Strings {
public:
    explicit Strings(const QStringList &values)
    {
        for (const auto &value : values) {
            storage_.append(value.toUtf8());
        }
        for (auto &value : storage_) {
            pointers_.append(value.data());
        }
    }

    VdStringList list() { return {static_cast<std::size_t>(pointers_.size()), pointers_.data()}; }

private:
    QList<QByteArray> storage_;
    QList<char *> pointers_;
};

class TraceLane final : public QObject {
public:
    TraceLane(vedit::app::ApplicationShell &shell, project::ProjectModel &model)
        : QObject(&shell), shell_(shell), model_(model)
    {
        for (std::size_t i = 0; i < kCommands.size(); ++i) {
            const auto command = kCommands[i];
            vedit::app::CommandSpec spec;
            spec.id = QString::fromLatin1(command.id);
            spec.text = QCoreApplication::translate("VEdit", command.label);
            spec.defaultShortcut = QKeySequence::fromString(QString::fromLatin1(command.shortcut),
                                                            QKeySequence::PortableText);
            spec.menu = QStringLiteral("project");
            spec.order = 74 + static_cast<int>(i);
            actions_[i] = shell_.commands()->add(spec);
            shell_.commands()->setHandler(spec.id, [this, command]() { request(command); });
        }
        gateTimer_.setInterval(180);
        connect(&gateTimer_, &QTimer::timeout, this, [this]() { updateGate(); });
        gateTimer_.start();
        pollTimer_.setInterval(35);
        connect(&pollTimer_, &QTimer::timeout, this, [this]() { poll(); });
        connect(&model_, &project::ProjectModel::stateChanged, this, &TraceLane::syncProject);
        connect(&model_, &project::ProjectModel::signalIndexRebuildRequested, this, [this]() {
            refreshRequested_ = true;
            resetRequest();
            release(preparing_);
        });
        connect(&shell_, &vedit::app::ApplicationShell::projectRootChanged, this, &TraceLane::dismissResults);
        connect(&watcher_, &QFileSystemWatcher::fileChanged, this, &TraceLane::markStale);
        connect(&watcher_, &QFileSystemWatcher::directoryChanged, this, &TraceLane::markStale);
        syncProject();
    }

    ~TraceLane() override
    {
        release(preparing_);
        release(job_);
        vd_service_destroy(service_);
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() == QEvent::DynamicPropertyChange) {
            const auto *change = static_cast<QDynamicPropertyChangeEvent *>(event);
            if (change->propertyName() == kSlangProperty) {
                if (job_ == 0 && preparing_ == 0 && !shell_.property(kSlangProperty).toString().isEmpty()) {
                    preparationError_.clear();
                    syncProject();
                }
            }
        }
        return QObject::eventFilter(watched, event);
    }

private:
    KTextEditor::View *view() const
    {
        const auto *pane = shell_.editorArea()->activePane();
        return pane != nullptr ? qobject_cast<KTextEditor::View *>(pane->editorWidget()) : nullptr;
    }

    QString unavailable(KTextEditor::View *editor) const
    {
        if (!model_.hasFilelist()) {
            return QCoreApplication::translate("VEdit", "Import a project file list to trace signals.");
        }
        if (model_.isPending()) {
            return QCoreApplication::translate("VEdit", "Signal tracing is waiting for the project file list to expand.");
        }
        if (job_ == 0 && model_.files().isEmpty()) {
            return QCoreApplication::translate("VEdit", "Signal tracing needs an expanded project file list.");
        }
        if (preparing_ == 0 && job_ == 0 && !preparationError_.isEmpty()) {
            return preparationError_;
        }
        const QString path = editor != nullptr ? editor->document()->url().toLocalFile() : QString();
        const auto *language = project::LanguageRegistry::instance().languageFor(path);
        if (language == nullptr || language->id != QStringLiteral("systemverilog")) {
            return QCoreApplication::translate("VEdit", "Open a Verilog or SystemVerilog file to trace signals.");
        }
        return editor->document()->isModified() ? QCoreApplication::translate("VEdit", "Save this file before tracing signals.") : QString();
    }

    void updateGate()
    {
        const QString reason = unavailable(view());
        QString detail = reason.isEmpty() ? snapshotStatus() : reason;
        if (detail.isEmpty()) {
            detail = QCoreApplication::translate("VEdit", "Trace the saved signal snapshot. Refresh the project to update it.");
        }
        for (auto *action : actions_) {
            action->setEnabled(reason.isEmpty());
            action->setToolTip(detail);
        }
    }

    QString snapshotStatus() const;
    void syncProject();
    void startPreparation(bool force);
    void pollPreparation();
    void preparationFailed(const QString &reason);
    void markStale();
    void watchInputs(const QJsonArray &dependencies, const QJsonArray &filelists = {});

    void release(std::uint64_t &job)
    {
        if (job != 0) {
            vd_hier_release(service_, job);
            job = 0;
        }
    }

    void resetRequest()
    {
        ++generation_;
        pending_ = false;
        continuationView_.clear();
    }

    void clearIndex()
    {
        resetRequest();
        release(preparing_);
        release(job_);
        watchInputs({});
        stale_ = false;
        preparationError_.clear();
        partialDiagnostic_.clear();
    }

    void dismissResults()
    {
        if (auto *dialog = dialog_.data()) {
            dialog_.clear();
            dialog->close();
        }
    }

    void request(Command command);
    void poll();
    void pollQuery();
    bool requestIsCurrent() const;
    void present(const QJsonObject &answer);
    void status(const QString &message, int timeout = 6000) { shell_.statusBar()->showMessage(message, timeout); }

    vedit::app::ApplicationShell &shell_;
    project::ProjectModel &model_;
    std::array<QAction *, kCommands.size()> actions_{};
    QTimer gateTimer_;
    QTimer pollTimer_;
    QFileSystemWatcher watcher_;
    VdService *service_ = nullptr;
    std::uint64_t job_ = 0;
    std::uint64_t preparing_ = 0;
    quint64 generation_ = 0;
    quint64 requestedGeneration_ = 0;
    bool pending_ = false;
    bool refreshRequested_ = false;
    bool stale_ = false;
    QString root_;
    Inputs inputs_;
    QString preparationError_;
    QString partialDiagnostic_;
    QPointer<KTextEditor::View> origin_;
    QPointer<KTextEditor::Document> originDocument_;
    QUrl originUrl_;
    QString originLine_;
    KTextEditor::Cursor caret_;
    QString file_;
    std::uint32_t tokenColumn_ = 0;
    QByteArray signalPath_;
    QString token_;
    QPointer<KTextEditor::View> continuationView_;
    KTextEditor::Cursor continuationCaret_;
    QByteArray continuationSignal_;
    Command command_ = kCommands.front();
    QPointer<QDialog> dialog_;
    std::array<QByteArray, 2> headerStates_;
};

QString TraceLane::snapshotStatus() const
{
    if (preparing_ != 0 || refreshRequested_) {
        return job_ == 0 ? QCoreApplication::translate("VEdit", "Preparing the project signal index…")
                         : QCoreApplication::translate("VEdit", "Updating the project signal index. New traces wait for the update.");
    }
    if (!preparationError_.isEmpty()) {
        return preparationError_;
    }
    QStringList notices;
    if (stale_) {
        notices.append(QCoreApplication::translate("VEdit", "Signal traces use the previous saved snapshot. Refresh the project to update it."));
    }
    if (!partialDiagnostic_.isEmpty()) {
        notices.append(QCoreApplication::translate("VEdit", "Showing a partial signal index. %1").arg(partialDiagnostic_));
    }
    return notices.join(QLatin1Char(' '));
}

void TraceLane::syncProject()
{
    if (root_ != model_.projectRoot()) {
        clearIndex();
        root_ = model_.projectRoot();
        inputs_ = {};
        refreshRequested_ = false;
    }
    if (root_.isEmpty() || !model_.hasFilelist()) {
        clearIndex();
        inputs_ = {};
        refreshRequested_ = false;
    } else if (model_.isPending()) {
        if (pending_) {
            resetRequest();
            status(QCoreApplication::translate("VEdit", "Project inputs changed. Run the trace again."));
        }
    } else {
        const bool refresh = std::exchange(refreshRequested_, false);
        if (!model_.lastError().isEmpty()) {
            if (refresh) {
                preparationFailed(model_.lastError());
            }
        } else {
            Inputs next{model_.filelists(), {}, model_.includeDirs(), model_.defines(),
                        model_.libFiles(), model_.libDirs(), model_.top()};
            for (const auto &path : model_.files()) {
                const auto *language = project::LanguageRegistry::instance().languageFor(path);
                if (language != nullptr && language->id == QStringLiteral("systemverilog")) {
                    next.files.append(path);
                }
            }
            const bool changed = next != inputs_;
            if (changed) {
                resetRequest();
                release(preparing_);
                stale_ = job_ != 0;
                preparationError_.clear();
                inputs_ = std::move(next);
            }
            if (inputs_.files.isEmpty() && (changed || refresh)) {
                preparationFailed(QCoreApplication::translate("VEdit", "There are no Verilog or SystemVerilog sources to trace."));
            } else if (!inputs_.files.isEmpty() && (changed || refresh
                || (preparing_ == 0 && job_ == 0 && preparationError_.isEmpty()))) {
                startPreparation(refresh || (changed && job_ != 0));
            }
        }
    }
    updateGate();
}

void TraceLane::watchInputs(const QJsonArray &dependencies, const QJsonArray &filelists)
{
    const auto watched = watcher_.files() + watcher_.directories();
    if (!watched.isEmpty()) {
        watcher_.removePaths(watched);
    }
    if (dependencies.isEmpty()) {
        return;
    }
    QStringList paths;
    for (const auto &filelist : filelists) {
        const QFileInfo info(filelist.toString());
        const auto path = info.exists() ? info.absoluteFilePath() : info.absolutePath();
        if (!paths.contains(path)) {
            paths.append(path);
        }
        if (paths.size() >= kWatchLimit) {
            break;
        }
    }
    for (const auto &dependency : dependencies) {
        if (paths.size() >= kWatchLimit) {
            break;
        }
        paths.append(dependency.toString());
    }
    paths.removeDuplicates();
    watcher_.addPaths(paths);
}

void TraceLane::markStale()
{
    if (job_ != 0 && !stale_) {
        stale_ = true;
        if (preparing_ == 0 && !pending_) {
            status(snapshotStatus());
        }
        updateGate();
    }
}

void TraceLane::startPreparation(bool force)
{
    release(preparing_);
    if (service_ == nullptr) {
        service_ = vd_service_create();
    }
    const QByteArray tool = shell_.property(kSlangProperty).toString().toUtf8();
    const QByteArray top = inputs_.top.toUtf8();
    const QByteArray root = root_.toUtf8();
    const auto key = QCryptographicHash::hash(root, QCryptographicHash::Sha256).toHex();
    const auto cache = QDir(shell_.stateDirectory())
        .absoluteFilePath(QStringLiteral("signal-trace/%1.v1").arg(QString::fromLatin1(key))).toUtf8();
    Strings source(inputs_.files);
    Strings includes(inputs_.includes);
    Strings defines(inputs_.defines);
    Strings libFiles(inputs_.libFiles);
    Strings libDirs(inputs_.libDirs);
    VdHierOptions options{};
    options.slang_binary = tool.isEmpty() ? nullptr : tool.constData();
    options.top = top.isEmpty() ? nullptr : top.constData();
    options.include_dirs = includes.list();
    options.defines = defines.list();
    const auto files = source.list();
    const auto libraryFiles = libFiles.list();
    const auto libraryDirectories = libDirs.list();
    const auto &filelists = model_.filelistManifest();
    preparing_ = vd_hier_trace_prepare_v2(service_, &files, &options, root.constData(),
                                         &libraryFiles, &libraryDirectories, cache.constData(), force ? 1u : 0u,
                                         filelists.isEmpty() ? nullptr : filelists.constData());
    preparationError_.clear();
    if (preparing_ == 0) {
        VdError error{};
        vd_service_error(service_, &error);
        preparationFailed(QString::fromUtf8(error.message));
        return;
    }
    status(snapshotStatus(), 0);
    pollTimer_.start();
}

void TraceLane::pollPreparation()
{
    char *json = nullptr;
    const int result = vd_hier_trace_prepare_poll(service_, preparing_, &json);
    if (result == VD_STATUS_PENDING) {
        return;
    }
    if (result == VD_STATUS_READY) {
        const auto answer = QJsonDocument::fromJson(QByteArray(json)).object();
        vd_string_free(json);
        const auto partial = answer.value(QStringLiteral("partial")).toString();
        if (job_ != 0 && partialDiagnostic_.isEmpty() && !partial.isEmpty()) {
            release(preparing_);
            preparationFailed(partial);
        } else {
            release(job_);
            job_ = std::exchange(preparing_, 0);
            stale_ = answer.value(QStringLiteral("stale")).toBool();
            partialDiagnostic_ = partial;
            watchInputs(answer.value(QStringLiteral("dependencies")).toArray(),
                        answer.value(QStringLiteral("filelists")).toArray());
            const auto replacementError = answer.value(QStringLiteral("replacementError")).toString();
            if (!replacementError.isEmpty()) {
                preparationFailed(replacementError);
            } else {
                const auto notice = snapshotStatus();
                status(notice.isEmpty() ? QCoreApplication::translate("VEdit", "Project signal index is ready.") : notice);
            }
        }
    } else {
        VdError error{};
        vd_service_error(service_, &error);
        release(preparing_);
        preparationFailed(QString::fromUtf8(error.message));
    }
    updateGate();
}

void TraceLane::preparationFailed(const QString &reason)
{
    preparationError_ = QCoreApplication::translate("VEdit", "Signal tracing failed. %1").arg(reason);
    if (job_ != 0) {
        stale_ = true;
        preparationError_ += QLatin1Char(' ') + QCoreApplication::translate("VEdit", "Using the previous signal snapshot. Refresh the project to retry.");
    } else {
        pending_ = false;
        preparationError_ += QLatin1Char(' ') + QCoreApplication::translate("VEdit", "Refresh the project to retry.");
    }
    status(preparationError_);
}

bool identifier(QChar ch)
{
    return ch.isLetterOrNumber() || ch == QLatin1Char('_') || ch == QLatin1Char('$');
}

void TraceLane::request(Command command)
{
    auto *editor = view();
    const QString reason = unavailable(editor);
    if (!reason.isEmpty()) {
        status(reason);
        return;
    }
    const auto caret = editor->cursorPosition();
    auto *document = editor->document();
    const QString line = document->line(caret.line());
    const bool continuing = continuationView_ == editor && continuationCaret_ == caret;
    int start = caret.column();
    token_.clear();
    if (!continuing) {
        continuationView_.clear();
        if (start < 0 || start >= line.size() || !identifier(line[start])) {
            status(QCoreApplication::translate("VEdit", "Place the cursor on a signal identifier."));
            return;
        }
        while (start > 0 && identifier(line[start - 1])) {
            --start;
        }
        int end = caret.column() + 1;
        while (end < line.size() && identifier(line[end])) {
            ++end;
        }
        token_ = line.mid(start, end - start);
    }
    dismissResults();
    caret_ = caret;
    signalPath_ = continuing ? continuationSignal_ : QByteArray{};
    originUrl_ = document->url();
    const QString path = originUrl_.toLocalFile();
    const QString canonical = QFileInfo(path).canonicalFilePath();
    file_ = canonical.isEmpty() ? path : canonical;
    origin_ = editor;
    originDocument_ = document;
    originLine_ = line;
    tokenColumn_ = static_cast<std::uint32_t>(start);
    command_ = command;
    if (job_ == 0 && preparing_ == 0) {
        status(QCoreApplication::translate("VEdit", "There are no Verilog or SystemVerilog sources to trace."));
        return;
    }
    requestedGeneration_ = generation_;
    pending_ = true;
    poll();
    if (pending_) {
        status(preparing_ != 0 ? QCoreApplication::translate("VEdit", "Trace request is waiting for the signal index…")
                               : QCoreApplication::translate("VEdit", "Looking up the signal trace…"), 0);
        pollTimer_.start();
    }
}

void TraceLane::poll()
{
    if (preparing_ != 0) {
        pollPreparation();
    }
    if (preparing_ == 0 && job_ != 0 && pending_) {
        pollQuery();
    }
    if (preparing_ == 0 && !pending_) {
        pollTimer_.stop();
    }
}

bool TraceLane::requestIsCurrent() const
{
    // The line includes the token and its surrounding text at the saved caret.
    return requestedGeneration_ == generation_ && origin_ && view() == origin_
        && originDocument_ && origin_->document() == originDocument_
        && originDocument_->url() == originUrl_ && !originDocument_->isModified()
        && origin_->cursorPosition() == caret_ && originDocument_->line(caret_.line()) == originLine_;
}

void TraceLane::pollQuery()
{
    if (!requestIsCurrent()) {
        pending_ = false;
        status(QCoreApplication::translate("VEdit", "Signal trace discarded because the editor position or content changed."));
        return;
    }
    const QByteArray file = file_.toUtf8();
    char *json = nullptr;
    const auto direction = (command_.driver ? 0u : 1u) + (command_.full ? 2u : 0u);
    const int result = vd_hier_trace_poll_at_signal(service_, job_, file.constData(),
        static_cast<std::uint32_t>(caret_.line()), tokenColumn_, direction,
        signalPath_.isEmpty() ? nullptr : signalPath_.constData(), &json);
    if (result == VD_STATUS_PENDING) {
        return;
    }
    pending_ = false;
    if (result != VD_STATUS_READY) {
        VdError error{};
        vd_service_error(service_, &error);
        status(QCoreApplication::translate("VEdit", "Signal tracing failed. %1").arg(QString::fromUtf8(error.message)), 0);
        return;
    }
    const auto answer = QJsonDocument::fromJson(QByteArray(json)).object();
    vd_string_free(json);
    present(answer);
}

QString directLocationOwner(const QJsonObject &row, const QString &rootInstance)
{
    const auto owner = row.value(QStringLiteral("locationInstancePath")).toString();
    if (!owner.isEmpty()) {
        return owner;
    }
    // Local assignments whose peer is in the root instance use that instance's edge site.
    const auto instance = row.value(QStringLiteral("instancePath")).toString();
    return row.value(QStringLiteral("detail")).toString() == QLatin1String("assign")
        && instance == rootInstance ? instance : QString();
}

signal_trace::Location directDestination(const QJsonObject &root, const QJsonArray &children)
{
    const auto first = children.at(0).toObject();
    const auto source = first.value(QStringLiteral("location")).toObject();
    const auto location = signal_trace::locationOf(source);
    if (children.size() == 1 || location.file.isEmpty()) {
        return location;
    }
    const auto rootPath = root.value(QStringLiteral("path")).toString();
    const auto separator = rootPath.lastIndexOf(QLatin1Char('.'));
    const auto rootInstance = separator > 0 ? rootPath.left(separator) : QString();
    const auto owner = directLocationOwner(first, rootInstance);
    if (owner.isEmpty()) {
        return {};
    }
    for (auto it = children.cbegin() + 1; it != children.cend(); ++it) {
        const auto row = (*it).toObject();
        if (row.value(QStringLiteral("location")).toObject() != source
            || directLocationOwner(row, rootInstance) != owner) {
            return {};
        }
    }
    return location;
}

void TraceLane::present(const QJsonObject &answer)
{
    using namespace signal_trace;
    const auto roots = answer.value(QStringLiteral("roots")).toArray();
    for (const auto &entry : roots) {
        const auto path = entry.toObject().value(QStringLiteral("signalPath")).toString();
        const auto name = path.section(QLatin1Char('.'), -1);
        if ((!token_.isEmpty() && name != token_)
            || (stale_ && !signalPath_.isEmpty() && path.toUtf8() != signalPath_)) {
            status(QCoreApplication::translate("VEdit", "The signal at the cursor differs from the saved snapshot. Refresh the project to update it."));
            return;
        }
    }
    const auto root = roots.isEmpty() ? QJsonObject{} : roots.at(0).toObject();
    const auto children = root.value(QStringLiteral("children")).toArray();
    const bool omitted = answer.value(QStringLiteral("truncated")).toBool()
        || answer.value(QStringLiteral("moreEndpoints")).toBool()
        || answer.value(QStringLiteral("moreMatches")).toBool();
    if (!omitted && (roots.isEmpty() || (roots.size() == 1 && children.isEmpty()))) {
        QString message = roots.isEmpty() ? QCoreApplication::translate("VEdit", "No elaborated signal at the cursor.")
            : command_.driver ? QCoreApplication::translate("VEdit", "No drivers found.") : QCoreApplication::translate("VEdit", "No loads found.");
        const auto detail = snapshotStatus();
        if (!detail.isEmpty()) {
            message += QLatin1Char(' ') + detail;
        }
        status(message);
        return;
    }
    if (!command_.full && roots.size() == 1 && !omitted) {
        const auto target = directDestination(root, children);
        if (!target.file.isEmpty()) {
            jumpTo(&shell_, target);
            status(snapshotStatus());
            return;
        }
    }
    const std::size_t mode = command_.full ? 1 : 0;
    const auto shownGeneration = generation_;
    auto shownAnswer = answer;
    shownAnswer[QStringLiteral("stale")] = stale_;
    dialog_ = showResults(&shell_, QCoreApplication::translate("VEdit", command_.label), shownAnswer,
                          command_.full, headerStates_[mode],
                          [this, shownGeneration](const Location &location, const QString &signalPath) {
        const bool jumped = jumpTo(&shell_, location);
        continuationView_.clear();
        if (jumped && !signalPath.isEmpty() && generation_ == shownGeneration) {
            auto *editor = view();
            const KTextEditor::Cursor destination(location.line, location.column);
            if (editor != nullptr && editor->cursorPosition() == destination
                && QFileInfo(editor->document()->url().toLocalFile()) == QFileInfo(location.file)) {
                continuationView_ = editor;
                continuationCaret_ = destination;
                continuationSignal_ = signalPath.toUtf8();
            }
        }
    });
    auto *header = dialog_->findChild<QTreeWidget *>()->header();
    connect(header, &QHeaderView::sectionResized, this, [this, header, mode]() {
        headerStates_[mode] = header->saveState();
    });
    status(snapshotStatus());
}
} // namespace

void installSignalTrace(vedit::app::ApplicationShell &shell, const IntegrationOptions &)
{
    if (auto *model = projectModelForShell(shell)) {
        shell.installEventFilter(new TraceLane(shell, *model));
    }
}
} // namespace vedit::workspace
