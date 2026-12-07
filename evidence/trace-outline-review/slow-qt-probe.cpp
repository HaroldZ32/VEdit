#include "app_shell.h"
#include "command_registry.h"
#include "editor_area.h"
#include "integration.h"
#include "ktexteditor_provider.h"
#include "project/project_integration.h"
#include "project/project_model.h"
#include "runtime_init.h"
#include "settings/settings_client.h"
#include "settings/settings_keys.h"

#include <KTextEditor/Document>
#include <KTextEditor/View>
#include <QAction>
#include <QApplication>
#include <QDialog>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <cstdio>

namespace {
using vedit::app::ApplicationShell;

bool until(const auto &predicate, qint64 timeoutMs)
{
    QElapsedTimer timer;
    timer.start();
    while (!predicate() && timer.elapsed() < timeoutMs) {
        QTest::qWait(10);
    }
    return predicate();
}

KTextEditor::View *activeView(ApplicationShell &shell)
{
    auto *pane = shell.editorArea()->activePane();
    return pane ? qobject_cast<KTextEditor::View *>(pane->editorWidget()) : nullptr;
}

QTreeWidget *visibleTrace(ApplicationShell &shell)
{
    auto *dialog = shell.findChild<QDialog *>(QStringLiteral("signal-trace-results"));
    return dialog && dialog->isVisible() ? dialog->findChild<QTreeWidget *>() : nullptr;
}

int fail(const char *reason)
{
    std::fprintf(stderr, "FAIL %s\n", reason);
    return 1;
}
}

int main(int argc, char **argv)
{
    vedit_runtime_init();
    QApplication app(argc, argv);
    std::setvbuf(stdout, nullptr, _IOLBF, 0);
    const auto args = app.arguments();
    if (args.size() != 3) {
        return fail("expected fixture directory and Slang wrapper");
    }
    QTemporaryDir project;
    QTemporaryDir state;
    if (!project.isValid() || !state.isValid()) {
        return fail("could not create isolated project and profile");
    }
    const QDir fixture(args[1]);
    const QDir root(project.path());
    for (const QString &name : {QStringLiteral("sources.f"), QStringLiteral("top.sv"),
                               QStringLiteral("leaf.sv"), QStringLiteral("cap.sv")}) {
        if (!QFile::copy(fixture.filePath(name), root.filePath(name))) {
            return fail("fixture copy failed");
        }
    }
    {
        using namespace vedit::workspace::settings;
        SettingsClient settings(state.filePath(QStringLiteral("settings.toml")));
        bool saved = false;
        settings.save({{QString::fromLatin1(keys::kSlang), args[2]}},
                      [&](bool ok, const QString &) { saved = ok; });
        if (!settings.flush() || !saved) {
            return fail("could not select the Slang wrapper in the isolated profile");
        }
    }
    vedit::app::ShellOptions options;
    options.projectRoot = project.path();
    options.stateDir = state.path();
    options.restoreSession = false;
    options.deferSessionRestore = true;
    options.showDefaultPanels = false;
    ApplicationShell shell(options);
    shell.setEditorProvider(vedit::editor::makeEditCoreProvider());
    vedit::workspace::installPanels(shell, {options.projectRoot, options.stateDir, true});
    shell.startSession();
    shell.show();
    if (!until([&] { return shell.property("vedit.diagnostics.toolchainSlang").toString() == args[2]; }, 8000)) {
        return fail("the profile did not select the requested Slang wrapper");
    }
    auto *projectModel = vedit::workspace::projectModelForShell(shell);
    auto *traceAction = shell.commands()->action(QStringLiteral("signal.trace.driver.chain"));
    if (!projectModel || !traceAction || !projectModel->files().isEmpty()) {
        return fail("expected an empty project and registered trace action before import");
    }
    const auto src = root.filePath(QStringLiteral("top.sv"));
    if (!shell.openPaths({src}) || !activeView(shell) || traceAction->isEnabled()) {
        return fail("expected top.sv open and project trace disabled before import");
    }
    QElapsedTimer importClock;
    importClock.start();
    QTimer::singleShot(30000, &shell, [&] {
        std::printf("PREPARATION elapsed_ms=%lld status='%s'\n", static_cast<long long>(importClock.elapsed()),
                    qPrintable(shell.statusBar()->currentMessage()));
    });
    if (!projectModel->importFilelists({root.filePath(QStringLiteral("sources.f"))})) {
        return fail("ordinary project filelist import failed");
    }
    if (!until([&] {
            return shell.statusBar()->currentMessage().contains(QStringLiteral("Project signal index is ready."));
        }, 52000)) {
        std::printf("IMPORT status='%s'\n", qPrintable(shell.statusBar()->currentMessage()));
        return fail("the signal index did not report ready within 52 seconds");
    }
    const auto elapsed = importClock.elapsed();
    std::printf("IMPORT files=%lld elapsed_ms=%lld status='%s'\n",
                static_cast<long long>(projectModel->files().size()), static_cast<long long>(elapsed),
                qPrintable(shell.statusBar()->currentMessage()));
    if (elapsed < 31000 || projectModel->files().size() != 3 || !traceAction->isEnabled()) {
        return fail("expected a prepared three-file project after the 31-second delay");
    }
    auto *view = activeView(shell);
    if (!view || view->document()->url().toLocalFile() != src) {
        return fail("expected the imported top.sv to remain active");
    }
    int activationCount = 0;
    QObject::connect(traceAction, &QAction::triggered, &shell, [&] { ++activationCount; });
    shell.activateWindow();
    view->setCursorPosition({5, 10});
    view->setFocus();
    QTest::qWait(30);
    QElapsedTimer actionClock;
    actionClock.start();
    QTest::keyClick(view, Qt::Key_F7, Qt::ShiftModifier);
    if (!until([&] { return visibleTrace(shell); }, 8000) || activationCount != 1) {
        return fail("Shift+F7 did not produce one trace action and a visible result window");
    }
    auto *results = visibleTrace(shell);
    std::printf("TRACE shortcut='Shift+F7' activations=%d elapsed_ms=%lld window='%s' columns=%d\n",
                activationCount, static_cast<long long>(actionClock.elapsed()),
                qPrintable(results->window()->windowTitle()), results->columnCount());
    QTreeWidgetItem *firstEndpoint = nullptr;
    bool secondEndpoint = false;
    for (QTreeWidgetItemIterator row(results); *row; ++row) {
        std::printf("ROW from='%s' to='%s' connection='%s' source='%s'\n",
                    qPrintable((*row)->text(0)), qPrintable((*row)->text(1)),
                    qPrintable((*row)->text(2)), qPrintable((*row)->text(3)));
        if ((*row)->text(2).contains(QStringLiteral("Port q (Out)"))) {
            if ((*row)->text(0) == QStringLiteral("top.u0.q") && (*row)->text(1) == QStringLiteral("top.first")) {
                firstEndpoint = *row;
            }
            if ((*row)->text(0) == QStringLiteral("top.u1.q") && (*row)->text(1) == QStringLiteral("top.second")) {
                secondEndpoint = true;
            }
        }
    }
    if (!firstEndpoint || !secondEndpoint) {
        return fail("trace results did not show both expected driver port endpoints");
    }
    results->setCurrentItem(firstEndpoint);
    QTest::keyClick(results, Qt::Key_Return);
    if (!until([&] {
            auto *current = activeView(shell);
            return current && current->document()->url().toLocalFile() == root.filePath(QStringLiteral("leaf.sv"))
                && current->cursorPosition() == KTextEditor::Cursor(0, 56);
        }, 5000)) {
        return fail("activating the rendered endpoint did not jump to leaf.sv:1:57");
    }
    std::printf("PASS source_jump=leaf.sv:1:57\n");
    return 0;
}
