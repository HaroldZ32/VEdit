// Product-seam self-test for T118: "the user opens a file and edits one line".
//
// It builds the REAL ApplicationShell, installs the diagnostics lane exactly like
// vedit-app does (no --project: the double-click case), opens a file in the active
// pane through the documented document seam, and then edits the BUFFER only.
//
// Asserted (headless, offscreen):
//   * opening a file starts an analysis on its own (no "Reparse Project" click);
//   * the panel shows "analyzed <file> ... diagnostic(s)" without any manual call;
//   * a buffer-only edit (deleted comma, not saved) produces a syntax diagnostic;
//   * the file on disk is untouched, which is what proves the BUFFER was linted.
//
// Runs with each real language server found by the product resolver and selects
// it through a private settings profile. Reports missing servers explicitly.
#include "diagnostics_controller.h"
#include "diagnostics_integration.h"
#include "diagnostics_panel.h"

#include "runtime_init.h"

#include "app_shell.h"
#include "editor_area.h"
#include "editor_provider.h"
#include "diagnostics_annotations.h"
#include "i18n.h"
#include "ktexteditor_provider.h"
#include "panel_registry.h"

#include <KTextEditor/AnnotationInterface>
#include <KTextEditor/Document>
#include <KTextEditor/View>

#include <QPixmap>

#include <QApplication>
#include <QBrush>
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QLabel>
#include <QMouseEvent>
#include <QTemporaryDir>
#include <QThread>
#include <QWidget>

#include <algorithm>
#include <cstdio>
#include <functional>
#include <memory>

namespace {

int g_checks = 0;
int g_failures = 0;
int g_skips = 0;

void check(const char *name, bool ok, const QString &detail = QString())
{
    ++g_checks;
    if (!ok) {
        ++g_failures;
    }
    std::printf("CHECK %s %s%s%s\n", name, ok ? "PASS" : "FAIL",
                detail.isEmpty() ? "" : "  ", detail.toUtf8().constData());
    std::fflush(stdout);
}

void skip(const char *name, const QString &why)
{
    ++g_skips;
    std::printf("CHECK %s SKIP (%s)\n", name, why.toUtf8().constData());
    std::fflush(stdout);
}

bool waitUntil(const std::function<bool()> &done, int timeoutMs)
{
    QElapsedTimer timer;
    timer.start();
    while (!done()) {
        if (timer.elapsed() > timeoutMs) {
            return false;
        }
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        QThread::msleep(10);
    }
    return true;
}

void checkLateSlangError(vedit::app::ApplicationShell &shell, vedit::app::EditorPane &pane,
                         vedit::workspace::diagnostics::DiagnosticsPanel &panel,
                         const QString &stateDir, const QString &unrelatedFile)
{
    constexpr int errorLine = 12702;
    const QString file = QDir(stateDir).filePath(QStringLiteral("t41_probe_top.v"));
    const QString unknown = QStringLiteral("t41_unresolved_device");
    QString source = QStringLiteral("module t41_supply_unit(input wire data); endmodule\n"
                                    "module t41_probe_top;\n");
    for (int line = 3; line <= 9563; ++line) {
        source += QStringLiteral("t41_supply_unit u_%1();\n").arg(line);
    }
    source += QStringLiteral("// padding\n").repeated(errorLine - 9563);
    source += unknown + QStringLiteral(" #(\n    .WIDTH(1)\n) u_t41_probe ();\nendmodule\n");
    const auto bytes = source.toUtf8();
    QFile onDisk(file);
    QString error;
    const bool written = onDisk.open(QIODevice::WriteOnly) && onDisk.write(bytes) == bytes.size();
    onDisk.close();
    check("late.saved-fixture", written && pane.openFile(file, &error), error);
    if (pane.currentFilePath() != file) {
        return;
    }
    auto *view = qobject_cast<KTextEditor::View *>(pane.editorWidget());
    if (view == nullptr) {
        check("late.view", false);
        return;
    }
    auto *controller = panel.controller();
    const bool diagnosed = waitUntil([&]() {
        const auto rows = controller->lowerRowsForFile(file);
        return panel.warningCount() >= 9500 && panel.errorCount() == 1
            && std::any_of(rows.cbegin(), rows.cend(), [&](const auto &row) {
                return row.line == errorLine && row.column == 0 && row.severity == 1
                    && row.message.contains(unknown);
            });
    }, 20000);
    check("late.outline-line-12703-column-1", diagnosed, panel.countsText());
    const vedit::editor::DiagnosticsAnnotations *annotations = nullptr;
    const bool marked = waitUntil([&]() {
        annotations = vedit::editor::DiagnosticsAnnotations::forView(view);
        return annotations != nullptr && annotations->underlineTextForLine(errorLine) == unknown
            && annotations->underlineStartsAt(errorLine, 0)
            && annotations->tooltipForLine(errorLine).contains(unknown);
    }, 4000);
    check("late.full-identifier-decoration", marked,
          annotations != nullptr ? annotations->underlineTextForLine(errorLine) : QString());
    check("late.outline-count-matches-rows", panel.statusText().contains(
        QStringLiteral("%1 diagnostic(s)").arg(panel.issueRowCount())), panel.statusText());

    const KTextEditor::Cursor inside(errorLine, static_cast<int>(unknown.size()) - 2);
    view->setCursorPosition(inside);
    QCoreApplication::processEvents();
    const QPoint point = view->cursorToCoordinate(inside) + QPoint(1, 3);
    auto *target = view->childAt(point);
    if (target != nullptr) {
        const QPoint local = target->mapFrom(view, point);
        QMouseEvent move(QEvent::MouseMove, local, target->mapToGlobal(local), Qt::NoButton,
                          Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(target, &move);
    }
    const auto popupVisible = [&]() {
        const auto *label = view->findChild<QLabel *>(QStringLiteral("veditHoverPopupText"));
        return label != nullptr && label->isVisible() && label->text().contains(unknown);
    };
    check("late.hover-on-identifier-tail", waitUntil(popupVisible, 3000));

    view->document()->removeText(KTextEditor::Range(errorLine, 0, errorLine + 3, 0));
    const bool cleared = waitUntil([&]() {
        return controller->analyzeWasDirty() && panel.warningCount() >= 9500
            && panel.errorCount() == 0 && !popupVisible()
            && annotations != nullptr && annotations->underlineRangeCountForLine(errorLine) == 0
            && annotations->tooltipForLine(errorLine).isEmpty();
    }, 20000);
    check("late.clean-edit-clears-gutter-underline-and-hover", cleared, panel.countsText());
    check("late.saved-source-unchanged", onDisk.open(QIODevice::ReadOnly) && onDisk.readAll() == bytes);
    onDisk.close();

    auto *other = shell.editorArea()->splitActive(Qt::Horizontal);
    if (other == nullptr || !other->openFile(unrelatedFile, &error)) {
        check("late.unrelated-split", false, error);
        return;
    }
    auto *otherView = qobject_cast<KTextEditor::View *>(other->editorWidget());
    const bool isolated = otherView != nullptr && waitUntil([&]() {
        const auto *otherAnnotations = vedit::editor::DiagnosticsAnnotations::forView(otherView);
        return controller->analyzeFileName() == unrelatedFile && otherAnnotations != nullptr
            && otherAnnotations->tooltipForLine(errorLine).isEmpty() && !popupVisible();
    }, 5000);
    check("late.unrelated-split", isolated);
    if (isolated) {
        auto *otherAnnotations = vedit::editor::DiagnosticsAnnotations::forView(otherView);
        const auto previous = otherAnnotations->entries();
        const vedit::editor::DiagnosticAnnotation warning{1, 1, 1, 1, 2, QStringLiteral("warning"), {}};
        const vedit::editor::DiagnosticAnnotation errorRow{1, 5, 1, 5, 1, QStringLiteral("error"), {}};
        otherAnnotations->setEntries({warning, errorRow});
        const QBrush background = otherView->annotationModel()->data(1, Qt::BackgroundRole).value<QBrush>();
        check("late.same-line-gutter-prefers-error", background.color() == vedit::editor::diagnosticsSeverityColor(1)
              && otherAnnotations->tooltipForLine(1) == QStringLiteral("warning\nerror"));
        otherAnnotations->setEntries(previous);
    }
}

void checkBufferSeam(const QString &stateDir, const QString &backend, const QString &parserError,
                     const QString &file, const QString &goodText, const QString &brokenText,
                     const QString &shotPath)
{
    std::printf("OBSERVED seam.backend='%s'\n", qPrintable(backend));
    QFile settings(vedit::app::i18n::settingsFilePath(stateDir));
    const QByteArray selection = QStringLiteral("\"tools.lsp_backend\" = \"%1\"\n")
                                     .arg(backend).toUtf8();
    const bool configured = QDir().mkpath(stateDir) && settings.open(QIODevice::WriteOnly)
                            && settings.write(selection) == selection.size() && settings.flush();
    settings.close();
    check("seam.backend-settings-written", configured, settings.fileName());
    if (!configured) {
        return;
    }

    vedit::app::ShellOptions options;
    options.stateDir = stateDir;
    options.restoreSession = false;
    options.showDefaultPanels = false;
    // The KTextEditor provider must outlive its shell.
    auto provider = vedit::editor::makeEditCoreProvider();
    check("seam.edit-core-provider", provider != nullptr);
    vedit::app::ApplicationShell shell(options);
    if (provider != nullptr) {
        shell.editorArea()->setProvider(provider.get());
    }
    shell.editorArea()->ensurePane();
    vedit::workspace::IntegrationOptions integration;
    integration.stateDir = stateDir; // no project: the double-click case
    vedit::workspace::installDiagnostics(shell, integration);
    shell.panels()->showPanel(QStringLiteral("outline"), &shell);
    shell.resize(1280, 860);
    shell.show();
    QCoreApplication::processEvents();

    auto *panel = shell.findChild<vedit::workspace::diagnostics::DiagnosticsPanel *>();
    auto *pane = shell.editorArea()->activePane();
    check("seam.panel-installed", panel != nullptr);
    check("seam.active-pane", pane != nullptr);
    if (panel == nullptr || pane == nullptr) {
        return;
    }

    auto *controller = panel->controller();
    const QString missingToolNotice = controller->toolchainReport().userMessage();
    const auto showsAnalysisStatus = [&](const QString &expected) {
        const QString status = panel->statusText();
        return missingToolNotice.isEmpty() ? status.contains(expected) : status == missingToolNotice;
    };
    QString openError;
    check("seam.file-opened", pane->openFile(file, &openError), openError);
    const bool analyzedAfterOpen = waitUntil([&]() {
        return controller->analyzeFileName() == file && controller->analysisCount() > 0
               && showsAnalysisStatus(QStringLiteral("analyzed"));
    }, 30000);
    check("seam.analysis-after-open", analyzedAfterOpen, panel->statusText());
    using FileStatus = vedit::workspace::diagnostics::DiagnosticsController::FileStatus;
    const auto hasErrorFreeVerdict = [controller, &file]() {
        const FileStatus status = controller->statusForFile(file);
        return status == FileStatus::Clean || status == FileStatus::Warning;
    };
    const bool cleanOnOpen = waitUntil(hasErrorFreeVerdict, 5000);
    check("seam.valid-source-has-no-errors", cleanOnOpen, panel->statusText());

    const QVariantMap badge = shell.property("vedit.diagnostics.badge").toMap();
    const QString requested = badge.value(QStringLiteral("requestedLsp")).toString();
    const QString effective = badge.value(QStringLiteral("effectiveLsp")).toString();
    check("seam.backend-selected", requested == backend && effective == backend
                                       && badge.value(QStringLiteral("lspOk")).toBool(),
          QStringLiteral("requested=%1 effective=%2 expected=%3").arg(requested, effective, backend));

    auto *editor = qobject_cast<KTextEditor::View *>(pane->editorWidget());
    auto *document = editor != nullptr ? editor->document() : nullptr;
    check("seam.ktexteditor-view", document != nullptr);
    if (document == nullptr) {
        return;
    }
    constexpr int errorLine = 1; // zero-based line of the removed comma
    constexpr int errorSeverity = 1;
    document->setText(brokenText);
    const auto hasParserError = [&]() {
        const auto rows = controller->mergedDiagnosticsForFile(file);
        return std::any_of(rows.cbegin(), rows.cend(), [&](const auto &row) {
            return row.file == file && row.line == errorLine && row.severity == errorSeverity
                   && row.source == backend && row.message == parserError;
        });
    };
    const QString unsaved = QStringLiteral("not saved");
    const bool diagnosed = waitUntil([&]() {
        return controller->analyzeWasDirty() && showsAnalysisStatus(unsaved) && hasParserError();
    }, 30000);
    check(missingToolNotice.isEmpty() ? "seam.panel-shows-buffer-source"
                                     : "seam.panel-shows-missing-tools",
          showsAnalysisStatus(unsaved), panel->statusText());
    check("seam.buffer-edit-diagnosed", diagnosed,
          QStringLiteral("%1 | parser message: %2 [%3]").arg(panel->statusText(), parserError, backend));
    QFile onDisk(file);
    const QString disk = onDisk.open(QIODevice::ReadOnly) ? QString::fromUtf8(onDisk.readAll())
                                                         : QString();
    check("seam.disk-untouched", disk == goodText, QStringLiteral("disk=%1 bytes").arg(disk.size()));
    check("seam.panel-lists-the-issue", panel->issueRowCount() > 0,
          QString::number(panel->issueRowCount()));

    auto *annotations = vedit::editor::DiagnosticsAnnotations::forView(editor);
    check("seam.annotations-installed", annotations != nullptr);
    if (annotations == nullptr) {
        return;
    }
    const auto isInlineError = [](const auto &entry) {
        return entry.line == errorLine && entry.severity == errorSeverity;
    };
    const QString expectedTooltip = QStringLiteral("%1 [%2]").arg(parserError, backend);
    const bool inlineError = waitUntil([&]() {
        const auto &entries = annotations->entries();
        const bool matchingAnnotation = std::any_of(entries.cbegin(), entries.cend(), [&](const auto &entry) {
            return isInlineError(entry) && entry.message == parserError && entry.rule == backend;
        });
        return matchingAnnotation && annotations->tooltipForLine(errorLine)
                                         .split(QLatin1Char('\n')).contains(expectedTooltip);
    }, 5000);
    check("seam.annotation-on-error-line", inlineError, annotations->tooltipForLine(errorLine));

    if (!shotPath.isEmpty()) {
        const QPixmap shot = shell.grab();
        check("seam.screenshot-saved", !shot.isNull() && shot.save(shotPath),
              QStringLiteral("%1 (%2x%3)").arg(shotPath).arg(shot.width()).arg(shot.height()));
    }

    const quint64 analyzedBeforeRepair = controller->analysisCount();
    document->setText(goodText);
    const bool errorsCleared = waitUntil([&]() {
        const auto &entries = annotations->entries();
        return controller->analysisCount() > analyzedBeforeRepair && hasErrorFreeVerdict()
               && std::none_of(entries.cbegin(), entries.cend(), isInlineError);
    }, 30000);
    check("seam.repaired-buffer-clears-error", diagnosed && inlineError && errorsCleared,
          panel->statusText());
    if (backend == QStringLiteral("slang")) {
        checkLateSlangError(shell, *pane, *panel, stateDir, file);
    }
}

} // namespace

int main(int argc, char **argv)
{
    // T134 / AGENT.md §4: this selftest builds the REAL shell and lets the
    // diagnostics lane drive real language servers through the Rust service
    // layer, so install the Rust runtime's SIGPIPE default before anything else.
    vedit_runtime_init();
    // batch-20261117 / AC-1: pin the XDG config home BEFORE QApplication, so
    // the AppConfigLocation the Preferences dialog writes to is a private
    // directory this test owns. The regression below needs the REAL store
    // location — the one Qt computes for the product's identity — not a guess.
    QTemporaryDir xdgConfigHome;
    if (xdgConfigHome.isValid()) {
        qputenv("XDG_CONFIG_HOME", xdgConfigHome.path().toUtf8());
    }
    QApplication app(argc, argv);
    // batch-20261117 / AC-1: `src/app/main.cpp` sets these two names before
    // installPanels(); AppConfigLocation is composed from them, so the
    // normal-launch install below must run under the same identity to observe
    // the very path the product stores its settings in.
    QCoreApplication::setOrganizationName(QStringLiteral("VEdit"));
    QCoreApplication::setApplicationName(QStringLiteral("vedit-app"));
    QTemporaryDir dir;
    if (!dir.isValid()) {
        skip("seam.temp-dir", QCoreApplication::translate("VEdit", "no temporary directory"));
        std::printf("VE-DIAGNOSTICS-PRODUCT-SEAM checks=%d failures=%d skipped=%d\n", g_checks,
                    g_failures, g_skips);
        return g_failures == 0 ? 0 : 1;
    }
    const QString file = dir.path() + QStringLiteral("/edited.sv");
    const QString goodText =
        QStringLiteral("module edited;\n  logic a, b;\n  always_comb begin\n    a = b;\n"
                       "  end\nendmodule\n");
    const QString brokenText =
        QStringLiteral("module edited;\n  logic a b;\n  always_comb begin\n    a = b;\n"
                       "  end\nendmodule\n");
    {
        QFile onDisk(file);
        check("seam.file-written", onDisk.open(QIODevice::WriteOnly)
                                      && onDisk.write(goodText.toUtf8()) == goodText.toUtf8().size());
    }

    // ---- batch-20261117 / AC-1 (Fix A): the NORMAL launch has no --state-dir.
    // The diagnostics lane must read the SAME `settings.toml` the Preferences
    // dialog writes (Qt's AppConfigLocation under XDG_CONFIG_HOME), never
    // `<applicationDirPath()>/settings.toml`: inside an AppImage the latter is
    // the read-only squashfs, where no store can exist, so SettingsWatcher
    // never fires and the tools-page backend / include dirs / defines / rules
    // are silently never applied. RED on the pre-fix code (that fallback).
    if (!xdgConfigHome.isValid()) {
        skip("seam.normal-launch-settings-path",
             QStringLiteral("no temporary XDG config home"));
    } else {
        vedit::app::ShellOptions normalOptions; // stateDir deliberately UNSET
        normalOptions.restoreSession = false;
        normalOptions.showDefaultPanels = false;
        vedit::app::DemoEditorProvider normalProvider;
        std::unique_ptr<vedit::app::ApplicationShell> normalShell(
            new vedit::app::ApplicationShell(normalOptions));
        normalShell->editorArea()->setProvider(&normalProvider);
        normalShell->editorArea()->ensurePane();
        vedit::workspace::IntegrationOptions normalIntegration;
        normalIntegration.projectRoot = QString();
        normalIntegration.stateDir = QString(); // no --state-dir: the double-click launch
        vedit::workspace::installDiagnostics(*normalShell, normalIntegration);

        // `vedit.diagnostics.projectEnv` is the lane's own published seam
        // (BackendWiring::publishProjectEnvironment) and carries the store path
        // it will hand the settings reader. A root switch publishes it
        // synchronously, so the assertion reads the same wiring the timeline
        // uses — no second implementation to trust.
        const QString normalRoot = dir.path() + QStringLiteral("/normal-launch-project");
        QDir().mkpath(normalRoot);
        QFile normalSource(normalRoot + QStringLiteral("/normal.sv"));
        if (normalSource.open(QIODevice::WriteOnly)) {
            normalSource.write("module normal; endmodule\n");
            normalSource.close();
        }
        normalShell->setProjectRoot(normalRoot);
        QCoreApplication::processEvents();
        const QVariantMap normalEnv =
            normalShell->property("vedit.diagnostics.projectEnv").toMap();
        const QString observedSettings =
            normalEnv.value(QStringLiteral("settingsPath")).toString();
        const QString expectedSettings = vedit::app::i18n::settingsFilePath(QString());
        std::printf("OBSERVED normal-launch settings-path observed='%s' expected='%s' "
                    "applicationDirPath='%s'\n",
                    qPrintable(observedSettings), qPrintable(expectedSettings),
                    qPrintable(QCoreApplication::applicationDirPath()));
        check("seam.normal-launch-settings-published",
              normalEnv.contains(QStringLiteral("settingsPath")),
              QStringLiteral("keys=%1").arg(normalEnv.keys().join(QLatin1Char(','))));
        check("seam.normal-launch-settings-path", observedSettings == expectedSettings,
              QStringLiteral("observed='%1' expected='%2'")
                  .arg(observedSettings, expectedSettings));
        check("seam.normal-launch-settings-not-appdir",
              !observedSettings.startsWith(QCoreApplication::applicationDirPath()
                                           + QLatin1Char('/')),
              observedSettings);
        // The product identity set in main.cpp puts the store at THIS path; a
        // helper that silently drifted would move the file away from the
        // Preferences dialog again, so pin the product path itself.
        check("seam.normal-launch-settings-xdg-product-path",
              expectedSettings
                  == QDir(xdgConfigHome.path())
                         .filePath(QStringLiteral("VEdit/vedit-app/settings.toml")),
              expectedSettings);
    }

    namespace diagnostics = vedit::workspace::diagnostics;
    const auto tools = diagnostics::resolveToolchain(diagnostics::applicationToolchainContext());
    const QString shotPath = qEnvironmentVariable("VEDIT_SEAM_SCREENSHOT");
    if (tools.verible.found()) {
        checkBufferSeam(dir.filePath(QStringLiteral("verible")), QStringLiteral("verible"),
                        QStringLiteral("syntax error at \"b\""), file, goodText, brokenText, shotPath);
    } else {
        skip("seam.verible", tools.missingMessage(diagnostics::ToolKind::Verible));
    }
    if (tools.slangServer.found()) {
        checkBufferSeam(dir.filePath(QStringLiteral("slang")), QStringLiteral("slang"),
                        QStringLiteral("expected ';'"), file, goodText, brokenText,
                        tools.verible.found() ? QString() : shotPath);
    } else {
        skip("seam.slang", tools.missingMessage(diagnostics::ToolKind::SlangServer));
    }

    // ---- reverse control: without ActiveFileWatcher the same open does NOT
    // analyse anything (so step 1 of the acceptance is not vacuous).
    {
        qputenv("VEDIT_NO_ACTIVE_FILE_WATCHER", "1");
        vedit::app::ShellOptions options2;
        options2.stateDir = dir.path() + QStringLiteral("/state2");
        options2.restoreSession = false;
        options2.showDefaultPanels = false;
        vedit::app::DemoEditorProvider provider2;
        std::unique_ptr<vedit::app::ApplicationShell> shell2(
            new vedit::app::ApplicationShell(options2));
        shell2->editorArea()->setProvider(&provider2);
        shell2->editorArea()->ensurePane();
        vedit::workspace::IntegrationOptions integration2;
        integration2.stateDir = dir.path() + QStringLiteral("/state2");
        vedit::workspace::installDiagnostics(*shell2, integration2);
        shell2->panels()->showPanel(QStringLiteral("outline"), shell2.get());
        shell2->show();
        QCoreApplication::processEvents();
        auto *panel2 = shell2->findChild<vedit::workspace::diagnostics::DiagnosticsPanel *>();
        auto *pane2 = shell2->editorArea()->activePane();
        check("seam.reverse-control-ready", panel2 != nullptr && pane2 != nullptr);
        if (panel2 != nullptr && pane2 != nullptr) {
            QString openError;
            check("seam.reverse-control-file-opened", pane2->openFile(file, &openError), openError);
            QElapsedTimer timer;
            timer.start();
            while (timer.elapsed() < 4000) {
                QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
                QThread::msleep(10);
            }
            std::printf("OBSERVED seam.reverse-control status='%s'\n",
                        panel2->statusText().toUtf8().constData());
            check("seam.reverse-control-no-analysis",
                  panel2->controller()->analysisCount() == 0
                      && !panel2->statusText().contains(QStringLiteral("analyzed")),
                  panel2->statusText());
        }
        qunsetenv("VEDIT_NO_ACTIVE_FILE_WATCHER");
    }

    std::printf("VE-DIAGNOSTICS-PRODUCT-SEAM checks=%d failures=%d skipped=%d\n", g_checks,
                g_failures, g_skips);
    std::fflush(stdout);
    return g_failures == 0 ? 0 : 1;
}
