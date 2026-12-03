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
#include <QDialog>
#include <QDynamicPropertyChangeEvent>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QPointer>
#include <QSet>
#include <QStatusBar>
#include <QTimer>
#include <QTreeWidget>
#include <vd_ffi.h>

#include <array>
#include <cstdint>

namespace vedit::workspace {
namespace {
constexpr qsizetype kWatchLimit = 4000;
constexpr auto kSlangProperty = "vedit.diagnostics.toolchainSlang";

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
        connect(&model_, &project::ProjectModel::stateChanged, this, [this]() { invalidate(); updateGate(); });
        connect(&shell_, &vedit::app::ApplicationShell::projectRootChanged, this, &TraceLane::dismissResults);
        connect(&watcher_, &QFileSystemWatcher::fileChanged, this, &TraceLane::invalidate);
        connect(&watcher_, &QFileSystemWatcher::directoryChanged, this, &TraceLane::invalidate);
        updateGate();
    }

    ~TraceLane() override
    {
        if (job_ != 0) {
            vd_hier_release(service_, job_);
        }
        vd_service_destroy(service_);
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() == QEvent::DynamicPropertyChange) {
            const auto *change = static_cast<QDynamicPropertyChangeEvent *>(event);
            if (change->propertyName() == kSlangProperty) {
                invalidate();
                updateGate();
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
        if (model_.isPending() || model_.files().isEmpty()) {
            return QCoreApplication::translate("VEdit", "Signal tracing needs an expanded project file list.");
        }
        if (shell_.property(kSlangProperty).toString().isEmpty()) {
            return QCoreApplication::translate("VEdit", "Signal tracing requires the slang compiler. Check Preferences → Tools.");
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
        for (auto *action : actions_) {
            action->setEnabled(reason.isEmpty());
            action->setToolTip(reason);
        }
    }

    void invalidate()
    {
        ++generation_;
        continuationView_.clear();
        pollTimer_.stop();
        if (job_ != 0) {
            vd_hier_release(service_, job_);
            job_ = 0;
        }
        const auto files = watcher_.files();
        if (!files.isEmpty()) {
            watcher_.removePaths(files);
        }
        const auto directories = watcher_.directories();
        if (!directories.isEmpty()) {
            watcher_.removePaths(directories);
        }
        if (pending_) {
            pending_ = false;
            status(QCoreApplication::translate("VEdit", "Project inputs changed. Run the trace again."));
        }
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
    quint64 generation_ = 0;
    quint64 requestedGeneration_ = 0;
    bool pending_ = false;
    bool cacheable_ = true;
    QPointer<KTextEditor::View> origin_;
    KTextEditor::Cursor caret_;
    QString file_;
    std::uint32_t tokenColumn_ = 0;
    QByteArray signalPath_;
    QPointer<KTextEditor::View> continuationView_;
    KTextEditor::Cursor continuationCaret_;
    QByteArray continuationSignal_;
    Command command_ = kCommands.front();
    QPointer<QDialog> dialog_;
    std::array<QByteArray, 2> headerStates_;
};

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
    const bool continuing = continuationView_ == editor && continuationCaret_ == caret;
    int start = caret.column();
    if (!continuing) {
        continuationView_.clear();
        const QString line = editor->document()->line(caret.line());
        if (start >= line.size() || !identifier(line[start])) {
            status(QCoreApplication::translate("VEdit", "Place the cursor on a signal identifier."));
            return;
        }
        while (start > 0 && identifier(line[start - 1])) {
            --start;
        }
    }
    dismissResults();
    caret_ = caret;
    signalPath_ = continuing ? continuationSignal_ : QByteArray{};
    const QString path = editor->document()->url().toLocalFile();
    const QString canonical = QFileInfo(path).canonicalFilePath();
    file_ = canonical.isEmpty() ? path : canonical;
    origin_ = editor;
    tokenColumn_ = static_cast<std::uint32_t>(start);
    command_ = command;
    if (job_ == 0) {
        if (service_ == nullptr) {
            service_ = vd_service_create();
        }
        const auto files = model_.files();
        QStringList inputs;
        for (const auto &file : files) {
            const auto *language = project::LanguageRegistry::instance().languageFor(file);
            if (language != nullptr && language->id == QStringLiteral("systemverilog")) {
                inputs.append(file);
            }
        }
        Strings source(inputs);
        Strings includes(model_.includeDirs());
        Strings defines(model_.defines());
        const auto libFileList = model_.libFiles();
        const auto libDirList = model_.libDirs();
        Strings libFiles(libFileList);
        Strings libDirs(libDirList);
        const QByteArray tool = shell_.property(kSlangProperty).toString().toUtf8();
        const QByteArray top = model_.top().toUtf8();
        const QByteArray root = model_.projectRoot().toUtf8();
        VdHierOptions options{};
        options.slang_binary = tool.constData();
        options.top = top.isEmpty() ? nullptr : top.constData();
        options.include_dirs = includes.list();
        options.defines = defines.list();
        auto watched = inputs + model_.filelists() + model_.includeDirs() + libFileList + libDirList;
        watched.append(file_);
        watched.removeDuplicates();
        cacheable_ = watched.size() <= kWatchLimit;
        if (cacheable_) {
            cacheable_ = watcher_.addPaths(watched).isEmpty();
        } else {
            // The request still runs, but incomplete watches cannot justify reuse.
            watcher_.addPath(file_);
        }
        const auto list = source.list();
        const auto libFilesView = libFiles.list();
        const auto libDirsView = libDirs.list();
        job_ = vd_hier_trace_start_v2(
            service_, &list, &options, root.constData(),
            libFileList.isEmpty() ? nullptr : &libFilesView,
            libDirList.isEmpty() ? nullptr : &libDirsView);
        if (job_ == 0) {
            VdError error{};
            vd_service_error(service_, &error);
            invalidate();
            status(QCoreApplication::translate("VEdit", "Could not start signal tracing. %1").arg(QString::fromUtf8(error.message)), 0);
            return;
        }
    }
    requestedGeneration_ = generation_;
    pending_ = true;
    poll();
    if (pending_) {
        status(QCoreApplication::translate("VEdit", "Analyzing project signals with slang…"), 0);
        pollTimer_.start();
    }
}

void TraceLane::poll()
{
    if (!pending_) {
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
    pollTimer_.stop();
    if (result != VD_STATUS_READY) {
        VdError error{};
        vd_service_error(service_, &error);
        invalidate();
        status(QCoreApplication::translate("VEdit", "Signal tracing failed. %1").arg(QString::fromUtf8(error.message)), 0);
        return;
    }
    const auto answer = QJsonDocument::fromJson(QByteArray(json)).object();
    vd_string_free(json);
    if (cacheable_ && answer.contains(QStringLiteral("dependencies"))) {
        const auto dependencies = answer.value(QStringLiteral("dependencies")).toArray();
        if (dependencies.isEmpty() || dependencies.size() > kWatchLimit) {
            cacheable_ = false;
        } else {
            QStringList additional;
            const auto currentFiles = watcher_.files();
            const QSet<QString> watched(currentFiles.cbegin(), currentFiles.cend());
            for (const auto &dependency : dependencies) {
                const QString path = dependency.toString();
                if (!path.isEmpty() && !watched.contains(path)) {
                    additional.append(path);
                }
            }
            additional.removeDuplicates();
            if (currentFiles.size() + watcher_.directories().size() + additional.size() > kWatchLimit
                || (!additional.isEmpty() && !watcher_.addPaths(additional).isEmpty())) {
                cacheable_ = false;
            }
        }
    }
    const bool current = requestedGeneration_ == generation_ && origin_ && view() == origin_
                         && origin_->cursorPosition() == caret_ && !origin_->document()->isModified();
    if (!cacheable_) {
        invalidate();
    }
    if (!current) {
        status(QCoreApplication::translate("VEdit", "Signal trace discarded because the editor position changed."));
        return;
    }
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
    const auto root = roots.isEmpty() ? QJsonObject{} : roots.at(0).toObject();
    const auto children = root.value(QStringLiteral("children")).toArray();
    if (roots.isEmpty() || (roots.size() == 1 && children.isEmpty())) {
        status(roots.isEmpty() ? QCoreApplication::translate("VEdit", "No elaborated signal at the cursor.")
                              : command_.driver ? QCoreApplication::translate("VEdit", "No drivers found.") : QCoreApplication::translate("VEdit", "No loads found."));
        return;
    }
    const bool omitted = answer.value(QStringLiteral("truncated")).toBool()
        || answer.value(QStringLiteral("moreEndpoints")).toBool()
        || answer.value(QStringLiteral("moreMatches")).toBool();
    if (!command_.full && roots.size() == 1 && !omitted) {
        const auto target = directDestination(root, children);
        if (!target.file.isEmpty()) {
            shell_.statusBar()->clearMessage();
            jumpTo(&shell_, target);
            return;
        }
    }
    const std::size_t mode = command_.full ? 1 : 0;
    const auto shownGeneration = generation_;
    dialog_ = showResults(&shell_, QCoreApplication::translate("VEdit", command_.label), answer,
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
    shell_.statusBar()->clearMessage();
}
} // namespace

void installSignalTrace(vedit::app::ApplicationShell &shell, const IntegrationOptions &)
{
    if (auto *model = projectModelForShell(shell)) {
        shell.installEventFilter(new TraceLane(shell, *model));
    }
}
} // namespace vedit::workspace
