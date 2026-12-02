#include "app_shell.h"
#include "command_registry.h"
#include "editor_area.h"
#include "ktexteditor_provider.h"
#include "panel_registry.h"
#include "runtime_init.h"
#include "vcs_history.h"
#include "vcs_integration.h"
#include "vcs_panel.h"

#include <KTextEditor/Document>
#include <KTextEditor/View>
#include <QApplication>
#include <QComboBox>
#include <QContextMenuEvent>
#include <QDialog>
#include <QDir>
#include <QDockWidget>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QFontMetrics>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMouseEvent>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>
#include <QStatusBar>
#include <QStyle>
#include <QStyleOptionButton>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QThread>
#include <QTimer>
#include <QTranslator>
#include <QTreeWidget>
#include <QUrl>

#include <cstdio>

namespace {
using namespace vedit;
using namespace vedit::workspace::vcs;

int failures = 0;

bool check(const char *label, bool result)
{
    std::printf("CHECK %s %s\n", label, result ? "PASS" : "FAIL");
    failures += !result;
    return result;
}

bool until(const auto &predicate)
{
    QElapsedTimer timer;
    timer.start();
    while (!predicate() && timer.elapsed() < 5000) {
        QApplication::processEvents();
        QThread::msleep(5);
    }
    return predicate();
}

bool run(const QString &tool, const QString &cwd, const QStringList &args)
{
    QProcess process;
    process.setWorkingDirectory(cwd);
    process.start(tool, args);
    const bool done = process.waitForFinished(5000) && process.exitCode() == 0;
    if (!done) { qWarning("fixture: %s", process.readAllStandardError().constData()); }
    return done;
}

bool put(const QString &path, const QByteArray &text)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(text) == text.size();
}

bool installSvnDelayProxy(const QString &root, const QString &svn)
{
    const QString bin = root + QStringLiteral("/svn-delay-bin");
    const QString wrapper = bin + QStringLiteral("/svn");
    QProcess help;
    help.start(svn, {QStringLiteral("help"), QStringLiteral("cat")});
    if (!help.waitForFinished(5000) || help.exitCode() != 0) { return false; }
    qputenv("VEDIT_TEST_SVN_CAT_KEYWORDS", help.readAllStandardOutput().contains("--ignore-keywords") ? "1" : "0");
    const QByteArray script = R"SH(#!/bin/sh
[ -r "$VEDIT_TEST_SVN_DELAY" ] || exec "$VEDIT_TEST_REAL_SVN" "$@"
state=$(cat "$VEDIT_TEST_SVN_DELAY")
[ -n "$state" ] || exec "$VEDIT_TEST_REAL_SVN" "$@"
mode=$(cat "$state/mode")
command=$1
if [ "$command" = cat ]; then
    for arg do
        if [ "$mode" = cat-repository ] && [ "$arg" = BASE ]; then
            exec "$VEDIT_TEST_REAL_SVN" "$@"
        fi
        if [ "$VEDIT_TEST_SVN_CAT_KEYWORDS" = 0 ] && [ "$arg" = --ignore-keywords ]; then
            exec "$VEDIT_TEST_REAL_SVN" "$@"
        fi
    done
    [ "$mode" != cat-repository ] || command=cat-repository
fi
if [ "$command" = "$mode" ] && mkdir "$state/started" 2>/dev/null; then
    remaining=400
    while [ ! -e "$state/release" ] && [ "$remaining" -gt 0 ]; do
        sleep 0.01
        remaining=$((remaining - 1))
    done
    "$VEDIT_TEST_REAL_SVN" "$@"
    result=$?
    printf '%s' "$result" > "$state/finished"
    exit "$result"
fi
exec "$VEDIT_TEST_REAL_SVN" "$@"
)SH";
    if (!QDir().mkpath(bin) || !put(wrapper, script)
        || !QFile::setPermissions(wrapper, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner)) {
        return false;
    }
    qputenv("VEDIT_TEST_SVN_DELAY", QFile::encodeName(root + QStringLiteral("/svn-delay-control")));
    qputenv("VEDIT_TEST_REAL_SVN", QFile::encodeName(svn));
    const QByteArray path = QFile::encodeName(bin) + ':' + qgetenv("PATH");
    qputenv("PATH", path);
    if (qEnvironmentVariableIsSet("VEDIT_HOST_PATH")) {
        qputenv("VEDIT_HOST_PATH", QFile::encodeName(bin) + ':' + qgetenv("VEDIT_HOST_PATH"));
    }
    return true;
}

bool runDelayedSvn(const QString &root, const QByteArray &command, const auto &start,
                   const auto &change, const auto &settled)
{
    QTemporaryDir state(root + QStringLiteral("/svn-delay-XXXXXX"));
    const QString control = root + QStringLiteral("/svn-delay-control");
    if (!state.isValid() || !put(state.filePath(QStringLiteral("mode")), command)
        || !put(control, QFile::encodeName(state.path()))) { return false; }
    const bool waiting = start() && until([&] { return QFileInfo(state.filePath(QStringLiteral("started"))).isDir(); });
    if (waiting) { change(); }
    const bool released = put(state.filePath(QStringLiteral("release")), {});
    const bool done = waiting && released && until([&] {
        QFile result(state.filePath(QStringLiteral("finished")));
        return result.open(QIODevice::ReadOnly) && result.readAll() == "0";
    });
    const bool result = done && until(settled);
    QFile::remove(control);
    return result;
}

QAction *action(VcsPanel &panel, const char *id)
{
    auto *button = panel.findChild<QPushButton *>(QStringLiteral("vcs-svn-actions"));
    auto *menu = button->menu();
    QMetaObject::invokeMethod(menu, "aboutToShow");
    return menu->findChild<QAction *>(QString::fromLatin1(id));
}

bool trigger(VcsPanel &panel, const char *id)
{
    auto *entry = action(panel, id);
    if (!entry || !entry->isEnabled()) { return false; }
    entry->trigger();
    return true;
}

void answerInput(const QString &response, bool multiline)
{
    QTimer::singleShot(0, qApp, [response, multiline] {
        auto *dialog = qobject_cast<QInputDialog *>(QApplication::activeModalWidget());
        if (!dialog) { return; }
        if (multiline) {
            if (auto *field = dialog->findChild<QPlainTextEdit *>()) { field->setPlainText(response); }
        } else {
            if (auto *field = dialog->findChild<QLineEdit *>()) { field->setText(response); }
        }
        dialog->accept();
    });
}

QDialog *visibleDialog(const QWidget &parent, const QString &title)
{
    for (auto *dialog : parent.findChildren<QDialog *>()) {
        if (dialog->isVisible() && dialog->windowTitle() == title) { return dialog; }
    }
    return nullptr;
}

QWidget *comparisonPage(const app::ApplicationShell &shell)
{
    return shell.findChild<QWidget *>(QStringLiteral("file-comparison"));
}

bool comparisonReady(const app::ApplicationShell &shell)
{
    const auto *page = comparisonPage(shell);
    const auto *status = page ? page->findChild<QLabel *>(QStringLiteral("compare-status")) : nullptr;
    return status && (status->text().startsWith(QStringLiteral("Difference")) || status->text() == QStringLiteral("No differences"));
}

KTextEditor::Document *comparisonDocument(const app::ApplicationShell &shell, const QString &name)
{
    auto *page = comparisonPage(shell);
    auto *view = page ? page->findChild<KTextEditor::View *>(name) : nullptr;
    return view ? view->document() : nullptr;
}

void closeComparison(app::ApplicationShell &shell)
{
    if (comparisonPage(shell)) {
        auto *pane = shell.editorArea()->activePane();
        const int index = pane->activeTabIndex();
        if (pane->isAuxiliaryTab(index)) { pane->closeTab(index); }
    }
    QApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
}

void capture(QWidget &widget, const char *name)
{
    const auto directory = qEnvironmentVariable("VEDIT_SVN_UI_CAPTURE");
    if (!directory.isEmpty()) { check(name, widget.grab().save(directory + u'/' + QString::fromLatin1(name) + QStringLiteral(".png"))); }
}

void clickRow(QWidget &viewport, const QRect &row, bool doubleClick = false)
{
    const QPoint point = row.intersected(viewport.rect()).center();
    const QPoint global = viewport.mapToGlobal(point);
    const auto send = [&](QEvent::Type type, Qt::MouseButtons buttons) {
        QMouseEvent event(type, QPointF(point), QPointF(global), Qt::LeftButton, buttons, Qt::NoModifier);
        QApplication::sendEvent(&viewport, &event);
    };
    send(QEvent::MouseButtonPress, Qt::LeftButton);
    send(QEvent::MouseButtonRelease, Qt::NoButton);
    if (doubleClick) {
        send(QEvent::MouseButtonDblClick, Qt::LeftButton);
        send(QEvent::MouseButtonRelease, Qt::NoButton);
    }
}

enum class PopupChoice { Cancel, Base, BeforeChange, Current, UnavailableBase };

bool chooseHistoryPopup(QTreeWidget &tree, QTreeWidgetItem *row, PopupChoice choice, bool chinese,
                        const std::function<bool()> &stillIdle = {})
{
    if (!row) { return false; }
    tree.scrollToItem(row);
    const QPoint point = tree.visualItemRect(row).intersected(tree.viewport()->rect()).center();
    const bool project = tree.objectName() == QStringLiteral("svn-project-changed-files");
    const auto menuName = project ? QStringLiteral("svn-project-comparison-menu") : QStringLiteral("svn-file-comparison-menu");
    QElapsedTimer elapsed;
    elapsed.start();
    bool checked = false;
    QTimer timer;
    QObject::connect(&timer, &QTimer::timeout, &tree, [&] {
        auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
        if (!menu) { return; }
        auto *base = menu->findChild<QAction *>(QStringLiteral("svn-compare-base"));
        auto *before = menu->findChild<QAction *>(QStringLiteral("svn-compare-before-change"));
        auto *current = menu->findChild<QAction *>(QStringLiteral("svn-compare-current-file"));
        const auto baseLabel = chinese ? QStringLiteral("与 BASE 比对") : QStringLiteral("Compare With BASE");
        const auto unavailable = chinese ? QStringLiteral("与 BASE 比对（不可用）") : QStringLiteral("Compare With BASE (unavailable)");
        const bool baseReady = base && (base->isEnabled() || base->text() == unavailable);
        const bool needsBaseState = choice == PopupChoice::Base || choice == PopupChoice::UnavailableBase || bool(stillIdle);
        if (needsBaseState && !baseReady && elapsed.elapsed() < 3000) { return; }
        timer.stop();
        checked = menu->objectName() == menuName && base && before && current && base->isVisible() && before->isVisible() && current->isVisible()
            && (base->text() == baseLabel || base->text() == unavailable)
            && before->text() == (chinese ? QStringLiteral("与改动前比对") : QStringLiteral("Compare With Version Before Change"))
            && current->text() == (chinese ? QStringLiteral("与当前文件比对") : QStringLiteral("Compare With Current File"))
            && (!stillIdle || stillIdle());
        if (checked && stillIdle && choice == PopupChoice::Cancel) {
            capture(*menu, project ? (chinese ? "project-history-menu-zh" : "project-history-menu")
                                   : (chinese ? "file-history-menu-zh" : "file-history-menu"));
        }
        if (checked && choice == PopupChoice::UnavailableBase) {
            checked = !base->isEnabled() && base->text() == unavailable;
        }
        QAction *action = nullptr;
        if (checked) {
            if (choice == PopupChoice::Base) { action = base; }
            if (choice == PopupChoice::BeforeChange) { action = before; }
            if (choice == PopupChoice::Current) { action = current; }
        }
        if (action && action->isEnabled()) {
            menu->setActiveAction(action);
            QKeyEvent enter(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
            QApplication::sendEvent(menu, &enter);
        } else {
            if (action) { checked = false; }
            QKeyEvent escape(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
            QApplication::sendEvent(menu, &escape);
        }
    });
    timer.start(5);
    QContextMenuEvent event(QContextMenuEvent::Mouse, point, tree.viewport()->mapToGlobal(point));
    QApplication::sendEvent(tree.viewport(), &event);
    return checked;
}

bool chooseProjectCompare(QTreeWidget &files, const QString &name, bool chinese = false)
{
    const auto rows = files.findItems(name, Qt::MatchExactly, 1);
    return rows.size() == 1 && chooseHistoryPopup(files, rows.front(), PopupChoice::Current, chinese);
}

QListWidgetItem *workingRow(QListWidget &changes, const QString &path)
{
    for (int index = 0; index < changes.count(); ++index) {
        auto *item = changes.item(index);
        if (item->data(Qt::UserRole).toString() == path) { return item; }
    }
    return nullptr;
}

bool compareSides(const app::ApplicationShell &shell, const char *leftText, const char *rightText,
                  bool workingCopy = false)
{
    if (!until([&] { return comparisonReady(shell); })) {
        qWarning("SVN comparison did not open: %s", qPrintable(shell.statusBar()->currentMessage()));
        return false;
    }
    const auto *left = comparisonDocument(shell, QStringLiteral("compare-left-editor"));
    const auto *right = comparisonDocument(shell, QStringLiteral("compare-right-editor"));
    const auto *page = comparisonPage(shell);
    const auto *leftLabel = page->findChild<QLabel *>(QStringLiteral("compare-label-left"));
    const auto *rightLabel = page->findChild<QLabel *>(QStringLiteral("compare-label-right"));
    const auto sideMatches = [](const KTextEditor::Document *doc, const QLabel *label, const char *expected) {
        if (!doc || !label) { return false; }
        return expected ? doc->text().contains(QString::fromUtf8(expected))
                        : doc->text().isEmpty() && label->text().contains(QStringLiteral("Absent at this revision"));
    };
    return sideMatches(left, leftLabel, leftText) && sideMatches(right, rightLabel, rightText)
        && !left->isReadWrite() && (workingCopy && rightText ? right->isReadWrite() : !right->isReadWrite());
}

bool historyButtonFits(const VcsHistoryPanel &history, const QPushButton &button)
{
    QStyleOptionButton option;
    option.initFrom(&button);
    option.text = button.text();
    const QRect contents = button.style()->subElementRect(QStyle::SE_PushButtonContents, &option, &button);
    const int textWidth = button.fontMetrics().horizontalAdvance(button.text());
    std::printf("SVN-HISTORY width=%d button=%d contents=%d text=%d %s\n", history.width(), button.width(),
                contents.width(), textWidth, qPrintable(button.text()));
    return button.isVisible() && button.isEnabled() && contents.width() >= textWidth
        && history.rect().contains(QRect(button.mapTo(&history, QPoint()), button.size()));
}

void checkHistoryCompareLayout(app::ApplicationShell &shell, VcsHistoryPanel &history, bool chinese = false)
{
    auto *commits = history.findChild<QTreeWidget *>(QStringLiteral("vcs-history-commits"));
    const auto *previous = history.findChild<QPushButton *>(QStringLiteral("vcs-history-action-compare"));
    const auto *working = history.findChild<QPushButton *>(QStringLiteral("svn-history-compare-working"));
    auto *dock = shell.panels()->dock(QStringLiteral("vcs"));
    if (!check("svn.ui.history-layout-controls", commits && previous && working && dock && commits->topLevelItemCount() > 0)) { return; }
    const int originalWidth = dock->width();
    commits->setCurrentItem(commits->topLevelItem(commits->topLevelItemCount() - 1));
    const QString previousLabel = chinese ? QStringLiteral("与上次修订比较") : QStringLiteral("Compare With Previous Revision");
    const QString workingLabel = chinese ? QStringLiteral("与工作副本比较") : QStringLiteral("Compare With Working Copy");
    for (const bool narrow : {false, true}) {
        if (narrow) { shell.resizeDocks({dock}, {500}, Qt::Horizontal); }
        QApplication::processEvents();
        const bool previousFits = historyButtonFits(history, *previous);
        const bool workingFits = historyButtonFits(history, *working);
        check("svn.ui.history-compare-previous-fits", previousFits && previous->text() == previousLabel);
        check("svn.ui.history-compare-working-fits", workingFits && working->text() == workingLabel);
        capture(shell, narrow ? "editor-file-history-narrow" : "editor-file-history");
    }
    shell.resizeDocks({dock}, {originalWidth}, Qt::Horizontal);
}

void exerciseActiveEditor(app::ApplicationShell &shell, VcsPanel &panel, VcsHistoryPanel &history,
                          const QString &root, const QString &working, const QString &peer)
{
    const auto file = QStringLiteral("a space.sv");
    const auto activePath = working + u'/' + file;
    const auto plainPath = root + QStringLiteral("/outside.sv");
    auto *historyAction = shell.commands()->action(QStringLiteral("file.svn-history"));
    auto *baseAction = shell.commands()->action(QStringLiteral("file.svn-compare-base"));
    QMenu *fileMenu = nullptr;
    for (auto *menu : shell.menuBar()->findChildren<QMenu *>()) {
        if (menu->actions().contains(historyAction) && menu->actions().contains(baseAction)) { fileMenu = menu; }
    }
    if (!check("svn.ui.editor-file-menu", fileMenu != nullptr)) { return; }

    shell.setProjectRoot(root);
    auto *selector = panel.findChild<QComboBox *>(QStringLiteral("svn-working-copy-selector"));
    if (!check("svn.ui.editor-copy-discovered", selector && until([&] { return selector->findData(peer) >= 0; }))) { return; }
    const int peerIndex = selector->findData(peer);
    selector->setCurrentIndex(peerIndex);
    emit selector->activated(peerIndex);
    if (!check("svn.ui.editor-different-copy-selected", QString::fromStdString(panel.root()) == peer)) { return; }
    auto *pane = shell.editorArea()->activePane();
    if (!check("svn.ui.editor-fixture", put(plainPath, "module outside; endmodule\n") && pane
              && pane->openFile(plainPath) && pane->openFile(activePath))) { return; }
    const int activeIndex = pane->tabIndexForPath(activePath);
    const int plainIndex = pane->tabIndexForPath(plainPath);
    if (!check("svn.ui.editor-file-tabs", activeIndex >= 0 && plainIndex >= 0)) { return; }
    pane->setActiveTab(activeIndex);
    auto *buffer = editor::documentFor(pane->editorWidget());
    if (!check("svn.ui.editor-unsaved-buffer", buffer && buffer->setText(QStringLiteral("module editor_unsaved; endmodule\n")) && buffer->isModified())) { return; }

    if (qEnvironmentVariableIsSet("VEDIT_SVN_UI_CAPTURE")) {
        fileMenu->popup(shell.menuBar()->mapToGlobal(QPoint(0, shell.menuBar()->height())));
        QApplication::processEvents();
        capture(*fileMenu, "editor-svn-file-menu");
        fileMenu->close();
    }

    const auto left = QStringLiteral("compare-left-editor");
    const auto right = QStringLiteral("compare-right-editor");
    const auto hasText = [&](const QString &side, const QString &text) {
        const auto *doc = comparisonDocument(shell, side);
        return doc && doc->text().contains(text);
    };
    baseAction->trigger();
    check("svn.ui.editor-base", until([&] { return comparisonReady(shell); })
          && hasText(left, QStringLiteral("selected_ui")) && comparisonDocument(shell, right) == buffer
          && hasText(right, QStringLiteral("editor_unsaved")) && !comparisonDocument(shell, left)->isReadWrite());
    if (auto *page = comparisonPage(shell)) { capture(*page, "editor-buffer-to-base"); }
    closeComparison(shell);
    pane->setActiveTab(activeIndex);

    historyAction->trigger();
    const auto *path = history.findChild<QLabel *>(QStringLiteral("svn-history-active-path"));
    const auto *manualPath = history.findChild<QLineEdit *>(QStringLiteral("vcs-history-path"));
    const auto activeHistory = [&] {
        return until([&] { return history.commitHashes() == QStringList({QStringLiteral("3"), QStringLiteral("2"), QStringLiteral("1")}); });
    };
    check("svn.ui.editor-history", activeHistory() && path && path->text() == file && manualPath && !manualPath->isVisible()
          && QString::fromStdString(history.lastRequest().root) == working && QString::fromStdString(panel.root()) == peer);
    auto *commits = history.findChild<QTreeWidget *>(QStringLiteral("vcs-history-commits"));
    auto *compareWorking = history.findChild<QPushButton *>(QStringLiteral("svn-history-compare-working"));
    auto *compareSelected = history.findChild<QPushButton *>(QStringLiteral("vcs-history-action-compare"));
    if (!check("svn.ui.editor-history-controls", compareWorking && compareSelected && commits && commits->topLevelItemCount() == 3)) { return; }
    checkHistoryCompareLayout(shell, history);
    commits->setCurrentItem(commits->topLevelItem(2));
    check("svn.ui.editor-compare-working-enabled", compareWorking->isEnabled());
    compareWorking->click();
    check("svn.ui.editor-revision-to-buffer", until([&] { return comparisonReady(shell); })
          && hasText(left, QStringLiteral("base_a")) && comparisonDocument(shell, right) == buffer
          && hasText(right, QStringLiteral("editor_unsaved")));
    closeComparison(shell);
    pane->setActiveTab(activeIndex);

    if (!check("svn.ui.editor-restores-file-history", activeHistory())) { return; }
    commits->setCurrentItem(commits->topLevelItem(1));
    compareSelected->click();
    check("svn.ui.editor-revision-change", compareSides(shell, "base_a", "selected_ui"));
    if (auto *page = comparisonPage(shell)) { capture(*page, "editor-revision-change"); }
    closeComparison(shell);
    pane->setActiveTab(activeIndex);

    if (!check("svn.ui.editor-empty-fixture", activeHistory() && buffer->setText(QString()) && buffer->isModified())) { return; }
    commits->setCurrentItem(commits->topLevelItem(1));
    compareWorking->click();
    check("svn.ui.editor-revision-to-empty-buffer", until([&] { return comparisonReady(shell); })
          && hasText(left, QStringLiteral("selected_ui")) && comparisonDocument(shell, right) == buffer && buffer->text().isEmpty());
    closeComparison(shell);
    pane->setActiveTab(activeIndex);
    buffer->setText(QStringLiteral("module editor_unsaved; endmodule\n"));

    baseAction->trigger();
    const QString loading = shell.statusBar()->currentMessage();
    pane->setActiveTab(plainIndex);
    check("svn.ui.editor-non-svn-actions", !historyAction->isEnabled() && !baseAction->isEnabled()
          && !compareWorking->isEnabled() && !compareSelected->isEnabled() && history.commitCount() == 0);
    pane->setActiveTab(activeIndex);
    check("svn.ui.editor-reject-stale-base", !loading.isEmpty() && until([&] {
        return shell.statusBar()->currentMessage() != loading;
    }) && !comparisonPage(shell) && activeHistory());

    const auto second = working + QStringLiteral("/b.sv");
    const auto onlySecondRevision = [&] { return history.commitHashes() == QStringList{QStringLiteral("1")}; };
    const auto historyIdle = [&] { return !history.loadingStateVisible(); };
    bool activeFileQueriesCoalesced = false;
    check("svn.ui.delay-file-log-new-editor", runDelayedSvn(root, "log", [&] {
        history.refresh();
        return history.loadingStateVisible();
    }, [&] {
        const auto issued = history.requestCount();
        pane->openFile(second);
        QApplication::processEvents();
        const bool firstSwitchCleared = history.loadingStateVisible() && history.commitCount() == 0;
        pane->setActiveTab(activeIndex);
        QApplication::processEvents();
        pane->openFile(second);
        QApplication::processEvents();
        activeFileQueriesCoalesced = firstSwitchCleared && history.loadingStateVisible()
            && history.commitCount() == 0 && history.requestCount() == issued;
    }, [&] { return historyIdle() && onlySecondRevision(); }));
    check("svn.ui.delay-file-log-keeps-only-latest-request", activeFileQueriesCoalesced);
    check("svn.ui.editor-switch-follow", path && path->text() == QStringLiteral("b.sv") && onlySecondRevision());
    pane->newDocument();
    check("svn.ui.editor-untitled-clears-history", history.commitCount() == 0 && historyIdle()
          && !compareWorking->isEnabled() && !compareSelected->isEnabled());
    check("svn.ui.editor-close-untitled-follows-file", pane->closeTab(pane->activeTabIndex()) && until(onlySecondRevision));
    const QString untracked = working + QStringLiteral("/untracked-history.sv");
    check("svn.ui.editor-untracked-empty-history", put(untracked, "module untracked; endmodule\n") && pane->openFile(untracked)
          && until([&] { return history.errorStateVisible(); }) && historyIdle()
          && history.commitCount() == 0 && !compareWorking->isEnabled());
    auto *dock = shell.panels()->dock(QStringLiteral("vcs"));
    if (dock) { dock->hide(); }
    pane->setActiveTab(pane->tabIndexForPath(activePath));
    if (dock) { dock->show(); }
    check("svn.ui.editor-reopening-history-follows-file", dock && activeHistory());
    shell.setProjectRoot({});
    historyAction->trigger();
    check("svn.ui.standalone-editor-file-history", shell.projectRoot().isEmpty() && activeHistory()
          && QString::fromStdString(history.lastRequest().root) == working);

    QFile disk(activePath);
    check("svn.ui.editor-buffer-preserved", buffer->isModified() && disk.open(QIODevice::ReadOnly)
          && disk.readAll() == QByteArray("module selected_ui; endmodule\n"));
}

void exerciseProjectComparisons(app::ApplicationShell &shell, QTabWidget &tabs, VcsPanel &panel,
                                VcsHistoryPanel &history, VcsHistoryPanel &fileHistory, const QString &svn,
                                const QString &root, const QString &url)
{
    const auto wc = root + QStringLiteral("/history wc");
    const auto project = wc + QStringLiteral("/project");
    const auto sibling = wc + QStringLiteral("/project-other");
    const auto nested = QStringLiteral("nested/new.sv");
    const auto modified = QStringLiteral("modified.sv");
    const auto deleted = QStringLiteral("deleted.sv");
    const auto added = QStringLiteral("新增 @ file.sv");
    const auto unversioned = QStringLiteral("unversioned.sv");
    const auto copied = QStringLiteral("copied.sv");
    if (!check("svn.ui.project-history-fixture", run(svn, root, {QStringLiteral("checkout"), QStringLiteral("-q"), url, wc})
        && QDir().mkpath(project + QStringLiteral("/nested")) && QDir().mkpath(sibling)
        && put(project + u'/' + modified, "module before_modify; endmodule\n")
        && put(project + u'/' + deleted, "module before_delete; endmodule\n")
        && run(svn, wc, {QStringLiteral("add"), QStringLiteral("project"), QStringLiteral("project-other")})
        && run(svn, wc, {QStringLiteral("commit"), QStringLiteral("-qm"), QStringLiteral("Project baseline")})
        && run(svn, project, {QStringLiteral("copy"), deleted, copied})
        && put(project + u'/' + copied, "module copied_then_modified; endmodule\n")
        && run(svn, project, {QStringLiteral("delete"), deleted})
        && put(project + u'/' + modified, "module after_modify; endmodule\n")
        && put(project + u'/' + added, "module after_add; endmodule\n")
        && put(project + u'/' + unversioned, "module local_unversioned; endmodule\n")
        && run(svn, project, {QStringLiteral("add"), added + u'@'})
        && put(project + u'/' + nested, "module nested_change; endmodule\n")
        && put(sibling + QStringLiteral("/outside.sv"), "module sibling_change; endmodule\n")
        && put(wc + QStringLiteral("/b.sv"), "module outside_project; endmodule\n"))) { return; }

    shell.setProjectRoot(project);
    tabs.setCurrentWidget(&panel);
    auto *changes = panel.findChild<QListWidget *>(QStringLiteral("vcs-changes"));
    const auto *inlineDiff = panel.findChild<QWidget *>(QStringLiteral("vcs-column-diff"));
    const auto localPath = [](const QString &name) { return QStringLiteral("project/") + name; };
    if (!check("svn.ui.working-snapshot-rows", changes && inlineDiff && until([&] {
            return workingRow(*changes, localPath(modified)) && workingRow(*changes, localPath(added))
                && workingRow(*changes, localPath(deleted)) && workingRow(*changes, localPath(unversioned));
        }))) { return; }
    const auto scoped = [&] {
        return workingRow(*changes, localPath(nested))
            && !workingRow(*changes, QStringLiteral("b.sv"))
            && !workingRow(*changes, QStringLiteral("project-other/outside.sv"));
    };
    check("svn.ui.working-open-folder-scope", changes->count() == 6 && scoped());
    capture(shell, "working-open-folder");
    const auto refreshed = QStringLiteral("nested/refresh.sv");
    const bool created = put(project + u'/' + refreshed, "module refreshed; endmodule\n");
    panel.refresh();
    check("svn.ui.working-open-folder-refresh", created && until([&] {
        return changes->count() == 7 && scoped() && workingRow(*changes, localPath(refreshed));
    }));
    shell.setProjectRoot(sibling);
    check("svn.ui.working-switch-within-copy", until([&] {
        return changes->count() == 1 && workingRow(*changes, QStringLiteral("project-other/outside.sv"));
    }));
    shell.setProjectRoot(project);
    check("svn.ui.working-switch-back", until([&] { return changes->count() == 7 && scoped(); }));
    if (!until([&] { return workingRow(*changes, localPath(modified)); })) { return; }
    auto *row = workingRow(*changes, localPath(modified));
    clickRow(*changes->viewport(), changes->visualItemRect(row));
    check("svn.ui.working-single-click-selects", changes->currentItem() == row && !comparisonPage(shell) && inlineDiff->isHidden());
    const auto chooseWorking = [&](const QString &name, bool compare) {
        auto *item = workingRow(*changes, localPath(name));
        if (!item) { return false; }
        changes->scrollToItem(item);
        clickRow(*changes->viewport(), changes->visualItemRect(item), compare);
        return changes->currentItem() == item;
    };
    const auto hasFileHistory = [&](const QString &name, bool enabled) {
        if (!chooseWorking(name, false)) { return false; }
        auto *button = panel.findChild<QPushButton *>(QStringLiteral("vcs-svn-compare"));
        if (!button || !button->menu()) { return false; }
        auto *action = button->menu()->findChild<QAction *>(QStringLiteral("svn-compare-file-history"));
        if (!action) { return false; }
        button->menu()->popup(button->mapToGlobal(button->rect().bottomLeft()));
        const bool buttonCorrect = action->isEnabled() == enabled;
        button->menu()->close();
        const auto pos = changes->visualItemRect(changes->currentItem()).center();
        bool contextCorrect = false;
        QTimer::singleShot(0, changes, [&] {
            auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
            if (!menu) { return; }
            auto *item = menu->findChild<QAction *>(QStringLiteral("svn-file-log"));
            contextCorrect = item && item->isEnabled() == enabled;
            menu->close();
        });
        QContextMenuEvent event(QContextMenuEvent::Mouse, pos, changes->viewport()->mapToGlobal(pos));
        QApplication::sendEvent(changes->viewport(), &event);
        return buttonCorrect && contextCorrect;
    };
    check("svn.ui.working-tree-history-targets-openable-file", hasFileHistory(modified, true) && hasFileHistory(deleted, false));
    const auto compareWorking = [&](const QString &name, const char *left, const char *right, const char *id, const char *image) {
        if (check(id, chooseWorking(name, true) && compareSides(shell, left, right, true))) {
            capture(*comparisonPage(shell), image);
        }
        closeComparison(shell);
    };
    compareWorking(modified, "before_modify", "after_modify", "svn.ui.working-base-double-click", "working-base-to-copy");
    compareWorking(added, nullptr, "after_add", "svn.ui.working-added-double-click", "working-added");
    compareWorking(deleted, "before_delete", nullptr, "svn.ui.working-deleted-double-click", "working-deleted");
    compareWorking(unversioned, nullptr, "local_unversioned", "svn.ui.working-unversioned-double-click", "working-unversioned");

    const QString reading = QStringLiteral("Reading SVN revisions…");
    const auto settled = [&] { return shell.statusBar()->currentMessage() != reading || comparisonPage(shell); };
    const auto startBase = [&] { return chooseWorking(modified, true) && shell.statusBar()->currentMessage() == reading; };
    check("svn.ui.delay-working-new-selection", runDelayedSvn(root, "cat", startBase, [&] {
        chooseWorking(added, false);
    }, settled) && !comparisonPage(shell));
    closeComparison(shell);
    check("svn.ui.delay-working-away-back", runDelayedSvn(root, "cat", startBase, [&] {
        tabs.setCurrentWidget(&history);
        tabs.setCurrentWidget(&panel);
    }, settled) && !comparisonPage(shell));
    closeComparison(shell);

    auto *dock = shell.panels()->dock(QStringLiteral("vcs"));
    if (check("svn.ui.delay-explicit-hidden-dock", dock != nullptr)) {
        dock->hide();
        check("svn.ui.delay-explicit-hidden-dock-compares", runDelayedSvn(root, "cat", [&] {
            panel.compareSvnFile(localPath(modified), {SvnRevisionKind::Base, 0});
            return shell.statusBar()->currentMessage() == reading;
        }, [] {}, [&] { return comparisonReady(shell); }) && compareSides(shell, "before_modify", "after_modify", true));
        closeComparison(shell);
        dock->show();
    }

    if (!check("svn.ui.project-history-commit", run(svn, wc, {QStringLiteral("commit"), QStringLiteral("-qm"), QStringLiteral("Project changes")})
        && put(wc + QStringLiteral("/b.sv"), "module unrelated_head; endmodule\n")
        && run(svn, wc, {QStringLiteral("commit"), QStringLiteral("-qm"), QStringLiteral("Outside project")}))) { return; }

    tabs.setCurrentWidget(&history);
    auto *revisions = history.findChild<QTreeWidget *>(QStringLiteral("vcs-history-commits"));
    auto *files = history.findChild<QTreeWidget *>(QStringLiteral("svn-project-changed-files"));
    if (!check("svn.ui.project-history-scope", revisions && files && until([&] { return history.commitCount() == 2; })
        && history.commitText(0, 3) == QStringLiteral("Project changes") && QString::fromStdString(history.root()) == project)) { return; }
    clickRow(*revisions->viewport(), revisions->visualItemRect(revisions->topLevelItem(0)));
    if (!check("svn.ui.project-history-revision-selection", until([&] { return files->topLevelItemCount() == 4; })
        && !comparisonPage(shell))) { return; }
    capture(shell, "project-history-changed-files");

    const auto compareFile = [&](const QString &name, char action, const char *left, const char *right, const char *id, const char *image) {
        const auto rows = files->findItems(name, Qt::MatchExactly, 1);
        if (rows.size() != 1 || rows.front()->text(0) != QString(QChar::fromLatin1(action))) { check(id, false); return; }
        files->scrollToItem(rows.front());
        clickRow(*files->viewport(), files->visualItemRect(rows.front()), true);
        if (check(id, compareSides(shell, left, right))) { capture(*comparisonPage(shell), image); }
        closeComparison(shell);
    };
    compareFile(modified, 'M', "before_modify", "after_modify", "svn.ui.project-history-modified", "project-history-modified");
    compareFile(added, 'A', nullptr, "after_add", "svn.ui.project-history-added", "project-history-added");
    compareFile(deleted, 'D', "before_delete", nullptr, "svn.ui.project-history-deleted", "project-history-deleted");
    compareFile(copied, 'A', "before_delete", "copied_then_modified", "svn.ui.project-history-copied", "project-history-copied");

    const auto compareCurrent = [&](const QString &name, const char *left, const char *right, const char *id) {
        const bool matches = chooseProjectCompare(*files, name) && compareSides(shell, left, right, true);
        if (check(id, matches)) { capture(*comparisonPage(shell), id); }
        closeComparison(shell);
    };
    compareCurrent(modified, "after_modify", "after_modify", "svn.ui.project-current-clean-disk");
    if (!check("svn.ui.project-current-dirty-fixture", put(project + u'/' + modified, "module dirty_disk; endmodule\n"))) { return; }
    compareCurrent(modified, "after_modify", "dirty_disk", "svn.ui.project-current-dirty-disk");
    auto *pane = shell.editorArea()->activePane();
    if (!check("svn.ui.project-current-buffer-fixture", pane->openFile(project + u'/' + modified))) { return; }
    auto *buffer = editor::documentFor(pane->editorWidget());
    if (!check("svn.ui.project-current-other-active-editor", buffer && buffer->setText(QStringLiteral("module other_unsaved; endmodule\n"))
          && pane->openFile(wc + QStringLiteral("/b.sv")))) { return; }
    check("svn.ui.project-current-nonactive-buffer", chooseProjectCompare(*files, modified)
          && compareSides(shell, "after_modify", "other_unsaved", true)
          && comparisonDocument(shell, QStringLiteral("compare-right-editor")) == buffer);
    closeComparison(shell);
    const auto modifiedPath = project + u'/' + modified;
    if (check("svn.ui.project-current-nontext-disk-fixture", put(modifiedPath, QByteArray(1, '\0')))) {
        if (check("svn.ui.project-current-buffer-before-disk-validation", chooseProjectCompare(*files, modified)
                  && compareSides(shell, "after_modify", "other_unsaved", true))) {
            auto *page = comparisonPage(shell);
            auto *save = page->findChild<QPushButton *>(QStringLiteral("compare-save-right"));
            if (save) { save->click(); }
            QFile disk(modifiedPath);
            const auto *status = page->findChild<QLabel *>(QStringLiteral("compare-status"));
            check("svn.ui.project-current-preserves-save-conflict", save && status && status->text().contains(QStringLiteral("changed outside"))
                  && disk.open(QIODevice::ReadOnly) && disk.readAll() == QByteArray(1, '\0'));
        }
        closeComparison(shell);
    }
    if (check("svn.ui.project-current-missing-disk-with-buffer-fixture", QFile::rename(modifiedPath, modifiedPath + QStringLiteral(".bak")))) {
        check("svn.ui.project-current-buffer-when-disk-missing", chooseProjectCompare(*files, modified)
              && compareSides(shell, "after_modify", "other_unsaved"));
        closeComparison(shell);
        check("svn.ui.project-current-restore-disk-fixture", QFile::rename(modifiedPath + QStringLiteral(".bak"), modifiedPath));
    }
    compareCurrent(added, "after_add", "after_add", "svn.ui.project-current-added");
    if (check("svn.ui.project-current-deleted-fixture", put(project + u'/' + deleted, "module recreated_locally; endmodule\n"))) {
        compareCurrent(deleted, nullptr, "recreated_locally", "svn.ui.project-current-deleted");
    }
    if (check("svn.ui.project-current-missing-fixture", QFile::rename(project + u'/' + copied, project + QStringLiteral("/moved.sv")))) {
        compareCurrent(copied, "copied_then_modified", nullptr, "svn.ui.project-current-missing-working-file");
    }

    const auto chooseRevision = [&] (int index) {
        auto *item = revisions->topLevelItem(index);
        if (!item) { return false; }
        revisions->scrollToItem(item);
        clickRow(*revisions->viewport(), revisions->visualItemRect(item));
        return revisions->currentItem() == item;
    };
    check("svn.ui.delay-project-snapshot-new-revision", runDelayedSvn(root, "cat", [&] {
        const auto rows = files->findItems(modified, Qt::MatchExactly, 1);
        if (rows.size() != 1) { return false; }
        clickRow(*files->viewport(), files->visualItemRect(rows.front()), true);
        return shell.statusBar()->currentMessage() == reading;
    }, [&] { chooseRevision(1); }, settled) && !comparisonPage(shell));
    closeComparison(shell);
    const auto baselineSelected = [&] {
        return !history.loadingStateVisible() && revisions->currentItem() == revisions->topLevelItem(1)
            && files->topLevelItemCount() == 2 && files->findItems(modified, Qt::MatchExactly, 1).size() == 1
            && files->findItems(copied, Qt::MatchExactly, 1).isEmpty();
    };
    check("svn.ui.delay-project-detail-new-revision", runDelayedSvn(root, "log", [&] {
        return chooseRevision(0);
    }, [&] { chooseRevision(1); }, baselineSelected));
    check("svn.ui.delay-project-current-new-revision", runDelayedSvn(root, "cat-repository", [&] {
        return chooseProjectCompare(*files, modified) && shell.statusBar()->currentMessage() == reading;
    }, [&] { chooseRevision(0); }, settled) && !comparisonPage(shell));

    tabs.setCurrentWidget(&fileHistory);
    if (check("svn.ui.file-history-deleted-path-is-untracked", pane->openFile(project + u'/' + deleted)
              && until([&] { return fileHistory.errorStateVisible(); }))) {
        check("svn.ui.file-history-untracked-has-no-prior-revisions", fileHistory.commitCount() == 0);
    }
    if (check("svn.ui.delay-file-history-log", pane->openFile(project + u'/' + modified)
              && until([&] { return fileHistory.commitCount() == 2; }))) {
        bool valid = false;
        const auto revision = fileHistory.commitHashes().front().toULongLong(&valid);
        const QString title = QStringLiteral("%1 at r%2").arg(localPath(modified)).arg(revision);
        check("svn.ui.delay-file-snapshot-away", valid && runDelayedSvn(root, "cat", [&] {
            emit fileHistory.svnSnapshotRequested(localPath(modified), revision, revision);
            return shell.statusBar()->currentMessage() == reading;
        }, [&] {
            tabs.setCurrentWidget(&panel);
        }, [&] { return shell.statusBar()->currentMessage() != reading || visibleDialog(shell, title); })
            && !visibleDialog(shell, title));
        if (auto *dialog = visibleDialog(shell, title)) { dialog->close(); }
    }

    const auto refreshProject = [&] {
        auto *refresh = history.findChild<QPushButton *>(QStringLiteral("vcs-history-action-refresh"));
        if (!refresh || !refresh->isEnabled()) { return false; }
        refresh->click();
        return true;
    };
    const auto projectIdle = [&] { return !history.loadingStateVisible(); };
    tabs.setCurrentWidget(&history);
    check("svn.ui.delay-project-log-away", until(projectIdle)
        && runDelayedSvn(root, "log", refreshProject, [&] { tabs.setCurrentWidget(&panel); }, projectIdle)
        && history.commitCount() == 0);
    tabs.setCurrentWidget(&history);
    check("svn.ui.delay-project-log-working-copy-switch", until(projectIdle)
        && runDelayedSvn(root, "log", refreshProject, [&] { shell.setProjectRoot(root + QStringLiteral("/wc")); }, [&] {
            return !history.loadingStateVisible() && history.commitCount() > 2
                && history.commitText(0, 3) == QStringLiteral("Outside project");
        }) && QString::fromStdString(history.root()) == root + QStringLiteral("/wc"));

    const QString subCheckout = root + QStringLiteral("/subdirectory checkout");
    if (!check("svn.ui.project-current-subdirectory-checkout-fixture", run(svn, root, {
            QStringLiteral("checkout"), QStringLiteral("-q"), url + QStringLiteral("/project"), subCheckout})
        && put(subCheckout + u'/' + modified, "module subcheckout_dirty; endmodule\n"))) { return; }
    shell.setProjectRoot(subCheckout);
    if (check("svn.ui.project-current-subdirectory-checkout-scope", until([&] { return history.commitCount() == 2; })
              && QString::fromStdString(history.root()) == subCheckout && chooseRevision(0)
              && until([&] { return files->topLevelItemCount() == 4; }))) {
        compareCurrent(modified, "after_modify", "subcheckout_dirty", "svn.ui.project-current-subdirectory-checkout");
        if (check("svn.ui.project-current-missing-checkout-fixture", QDir(root).rename(
                QStringLiteral("subdirectory checkout"), QStringLiteral("subdirectory offline")))) {
            check("svn.ui.project-current-missing-checkout", chooseProjectCompare(*files, modified) && until([&] {
                return shell.statusBar()->currentMessage().contains(QStringLiteral("outside the SVN working copy"));
            }) && !comparisonPage(shell));
        }
    }
}

void exercise(const QString &svn, const QString &root, const QString &url, bool chinese)
{
    const auto working = root + QStringLiteral("/wc");
    const auto first = working + QStringLiteral("/a space.sv");
    const auto second = working + QStringLiteral("/b.sv");
    app::ShellOptions options;
    options.stateDir = root + QStringLiteral("/state");
    options.restoreSession = false;
    options.showDefaultPanels = false;
    options.deferSessionRestore = true;
    app::ApplicationShell shell(options);
    shell.setEditorProvider(editor::makeEditCoreProvider());
    workspace::installVcs(shell, {});
    shell.startSession();
    shell.setProjectRoot(working);
    shell.resize(1220, 760);
    shell.show();
    shell.panels()->showPanel(QStringLiteral("vcs"), &shell);
    auto *panel = shell.findChild<VcsPanel *>();
    auto *history = shell.findChild<VcsHistoryPanel *>(QStringLiteral("vcs-history-panel"));
    auto *projectHistory = shell.findChild<VcsHistoryPanel *>(QStringLiteral("svn-project-history-panel"));
    auto *tabs = shell.findChild<QTabWidget *>(QStringLiteral("vcs-tabs"));
    if (!check("svn.ui.ready", panel && history && projectHistory && tabs && until([&] { return panel->fileCount() == 2; }))) { return; }
    const int projectIndex = tabs->indexOf(projectHistory);
    check("svn.ui.project-history-sibling", projectIndex == 2 && tabs->isTabVisible(projectIndex)
        && tabs->tabText(projectIndex) == (chinese ? QStringLiteral("项目历史") : QStringLiteral("Project History")));
    if (chinese) {
        auto *fileHistory = shell.commands()->action(QStringLiteral("file.svn-history"));
        if (check("svn.ui.zh-history-action", shell.openPaths({first}) && fileHistory && fileHistory->isEnabled()
                  && fileHistory->text() == QStringLiteral("当前文件：SVN 历史"))) {
            fileHistory->trigger();
            if (check("svn.ui.zh-file-history", until([&] { return history->commitCount() == 1; }))) {
                check("svn.ui.zh-file-history-clears-opening-prompt", history->messageText().isEmpty());
                checkHistoryCompareLayout(shell, *history, true);
            }
        }
        tabs->setCurrentWidget(projectHistory);
        auto *revisions = projectHistory->findChild<QTreeWidget *>(QStringLiteral("vcs-history-commits"));
        auto *files = projectHistory->findChild<QTreeWidget *>(QStringLiteral("svn-project-changed-files"));
        if (check("svn.ui.zh-project-history", revisions && files && until([&] { return projectHistory->commitCount() == 1; }))) {
            revisions->setCurrentItem(revisions->topLevelItem(0));
            check("svn.ui.zh-project-history-compare-current", until([&] { return files->topLevelItemCount() == 2; })
                  && chooseProjectCompare(*files, QStringLiteral("a space.sv"), true));
            check("svn.ui.zh-project-history-compare-sides", until([&] {
                const auto *left = comparisonDocument(shell, QStringLiteral("compare-left-editor"));
                const auto *right = comparisonDocument(shell, QStringLiteral("compare-right-editor"));
                return left && right && left->text().contains(QStringLiteral("base_a")) && right->text().contains(QStringLiteral("selected_ui"));
            }));
            closeComparison(shell);
        }
        return;
    }
    auto *changes = panel->findChild<QListWidget *>(QStringLiteral("vcs-changes"));
    check("svn.ui.history-deferred", history->commitCount() == 0);
    panel->setConfirmProvider([](const QString &, const QString &) { return true; });
    const auto done = [&] { return until([&] { return !panel->writeInFlight(); }) && panel->lastWriteOk(); };
    panel->selectFile("a space.sv");
    answerInput(QStringLiteral("UI group"), false);
    check("svn.ui.assign-changelist", trigger(*panel, "svn-changelist") && done() && until([&] {
        return panel->fileText(0).contains(QStringLiteral("UI group")) || panel->fileText(1).contains(QStringLiteral("UI group"));
    }));
    check("svn.ui.open-file", shell.openPaths({first}));
    auto *document = editor::documentFor(shell.editorArea()->activePane()->editorWidget());
    check("svn.ui.editor-gutter", document && until([&] { return (document->mark(0) & KTextEditor::Document::markType27) != 0; }));
    capture(shell, "working-tree-and-gutter");
    check("svn.ui.patch-changelist", trigger(*panel, "svn-patch-changelist") && until([&] {
        const auto *patch = visibleDialog(*panel, QStringLiteral("SVN Patch"));
        if (!patch) { return false; }
        const QString text = patch->findChild<QPlainTextEdit *>()->toPlainText();
        return text.contains(QStringLiteral("selected_ui")) && !text.contains(QStringLiteral("unselected_ui"));
    }));
    if (auto *patch = visibleDialog(*panel, QStringLiteral("SVN Patch"))) {
        capture(*patch, "changelist-patch");
        patch->close();
    }
    answerInput(QStringLiteral("UI selected commit"), true);
    check("svn.ui.commit-selected", trigger(*panel, "svn-commit-selected") && done() && until([&] {
        return changes->count() == 1 && changes->item(0)->text().contains(QStringLiteral("b.sv"));
    }));
    check("svn.ui.gutter-clears-on-commit", document && until([&] { return (document->mark(0) & KTextEditor::Document::markType27) == 0; }));
    panel->selectFile("b.sv");
    bool pickerFilled = false;
    QTimer::singleShot(0, qApp, [&] {
        auto *commit = qobject_cast<QInputDialog *>(QApplication::activeModalWidget());
        if (!commit) { return; }
        auto *previous = commit->findChild<QPushButton *>(QStringLiteral("svn-previous-message"));
        if (!previous) { commit->reject(); return; }
        auto *poll = new QTimer(commit);
        QObject::connect(poll, &QTimer::timeout, commit, [poll, commit, &pickerFilled] {
            auto *active = qobject_cast<QInputDialog *>(QApplication::activeModalWidget());
            if (active && active != commit) {
                active->accept();
            } else if (commit->textValue() == QStringLiteral("UI selected commit")) {
                poll->stop();
                pickerFilled = true;
                commit->reject();
            }
        });
        poll->start(10);
        QTimer::singleShot(4000, commit, &QDialog::reject);
        previous->click();
    });
    check("svn.ui.previous-message-picker", trigger(*panel, "svn-commit-selected") && pickerFilled);

    tabs->setCurrentWidget(history);
    check("svn.ui.history-automatically-follows-open-file", until([&] { return history->commitCount() == 2; }));
    history->search(QStringLiteral("UI selected"));
    check("svn.ui.text-search", until([&] { return history->commitCount() == 1; }) && history->commitText(0, 3).contains(QStringLiteral("UI selected commit")));
    history->search(QStringLiteral("r1"));
    check("svn.ui.revision-search", until([&] { return history->commitHashes() == QStringList{QStringLiteral("1")}; }));
    history->search(QString());
    check("svn.ui.file-log", until([&] { return history->commitHashes() == QStringList({QStringLiteral("2"), QStringLiteral("1")}); }));
    capture(shell, "file-history");
    emit history->svnBaseComparisonRequested(QStringLiteral("a space.sv"), 1, 2);
    check("svn.ui.revision-to-base", until([&] {
        return comparisonReady(shell);
    }));
    closeComparison(shell);

    auto *repositories = history->findChild<QComboBox *>(QStringLiteral("svn-saved-repositories"));
    auto *addRepository = history->findChild<QPushButton *>(QStringLiteral("svn-repository-add"));
    auto *removeRepository = history->findChild<QPushButton *>(QStringLiteral("svn-repository-remove"));
    auto *pane = shell.editorArea()->activePane();
    pane->newDocument();
    check("svn.ui.history-no-manual-svn-target", !repositories->isVisible() && !addRepository->isVisible()
          && history->commitCount() == 0);
    shell.setProjectRoot({});
    if (!check("svn.ui.saved-repositories-independent", repositories->isVisible() && addRepository->isVisible())) { return; }
    answerInput(url, false);
    addRepository->click();
    check("svn.ui.add-saved-repository", until([&] { return repositories->currentData().toString() == url && history->commitCount() == 2; }));
    QFile saved(root + QStringLiteral("/state/svn-repositories.json"));
    check("svn.ui.persist-saved-repository", saved.open(QIODevice::ReadOnly) && saved.readAll().contains(url.toUtf8()));
    history->selectCommit(QStringLiteral("2"));
    check("svn.ui.remote-detail", until([&] { return history->detailText().contains(QStringLiteral("/a space.sv")); }));
    emit history->svnRemoteFileRequested(url, QStringLiteral("/a space.sv"), 2, false, false);
    check("svn.ui.open-remote-revision", until([&] {
        const auto *snapshot = visibleDialog(shell, QStringLiteral("/a space.sv at r2"));
        return snapshot && snapshot->findChild<QPlainTextEdit *>()->toPlainText().contains(QStringLiteral("selected_ui"));
    }));
    if (auto *snapshot = visibleDialog(shell, QStringLiteral("/a space.sv at r2"))) {
        capture(*snapshot, "remote-revision"); snapshot->close();
    }
    emit history->svnRemoteFileRequested(url, QStringLiteral("/a space.sv"), 2, false, true);
    check("svn.ui.remote-shared-comparison", until([&] { return comparisonReady(shell); }));
    closeComparison(shell);
    removeRepository->click();
    check("svn.ui.remove-saved-repository", repositories->count() == 1);
    shell.setProjectRoot(working);

    tabs->setCurrentWidget(panel);
    const auto peer = root + QStringLiteral("/peer");
    check("svn.ui.remote-fixture", run(svn, root, {QStringLiteral("checkout"), QStringLiteral("-q"), url, peer})
          && put(peer + QStringLiteral("/a space.sv"), "module remote_change; endmodule\n")
          && run(svn, peer, {QStringLiteral("commit"), QStringLiteral("-qm"), QStringLiteral("Remote edit")}));
    check("svn.ui.remote-refresh", until([&] { return panel->backend() == Backend::Subversion; })
          && trigger(*panel, "svn-remote-refresh") && until([&] {
        return visibleDialog(*panel, QStringLiteral("Incoming SVN Changes")) != nullptr;
    }) && panel->headerText().contains(QStringLiteral("1 incoming")));
    if (auto *incoming = visibleDialog(*panel, QStringLiteral("Incoming SVN Changes"))) {
        capture(*incoming, "incoming-changes");
        auto *entries = incoming->findChild<QListWidget *>();
        entries->setCurrentRow(0);
        for (auto *button : incoming->findChildren<QPushButton *>()) {
            if (button->text() == QStringLiteral("Compare With HEAD")) { button->click(); break; }
        }
        check("svn.ui.incoming-shared-comparison", until([&] {
            return comparisonReady(shell);
        }));
        closeComparison(shell);
        incoming->close();
    }
    auto *checkout = shell.commands()->action(QStringLiteral("file.svn-checkout"));
    if (checkout) {
        QTimer::singleShot(0, qApp, [&] {
            auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
            if (!dialog) { return; }
            dialog->findChild<QLineEdit *>(QStringLiteral("svn-checkout-url"))->setText(url);
            dialog->findChild<QLineEdit *>(QStringLiteral("svn-checkout-parent"))->setText(root);
            dialog->findChild<QLineEdit *>(QStringLiteral("svn-checkout-name"))->setText(QStringLiteral("new wc"));
            capture(*dialog, "checkout-dialog");
            dialog->accept();
        });
        checkout->trigger();
    }
    check("svn.ui.file-menu-checkout", checkout && until([&] { return shell.projectRoot() == root + QStringLiteral("/new wc"); }));
    check("svn.ui.unselected-edit-on-disk", QFile::exists(second));
    exerciseActiveEditor(shell, *panel, *history, root, working, peer);
    exerciseProjectComparisons(shell, *tabs, *panel, *projectHistory, *history, svn, root, url);
}

void exerciseComparisonMenus(const QString &svn, const QString &admin, const QString &root, bool chinese)
{
    const auto repository = root + QStringLiteral("/menu-repo");
    const auto wc = root + QStringLiteral("/menu-wc");
    const auto name = QStringLiteral("specimen.sv");
    const auto retired = QStringLiteral("retired.sv");
    const auto path = wc + u'/' + name;
    const auto external = root + QStringLiteral("/menu-other.sv");
    const auto commit = [&](const QString &message) { return run(svn, wc, {QStringLiteral("commit"), QStringLiteral("-qm"), message}); };
    if (!check("svn.ui.compare-menu-fixture", run(admin, root, {QStringLiteral("create"), repository})
        && run(svn, root, {QStringLiteral("checkout"), QStringLiteral("-q"), QUrl::fromLocalFile(repository).toString(), wc})
        && put(path, "module previous_revision; endmodule\n") && put(wc + u'/' + retired, "module retired_before; endmodule\n")
        && run(svn, wc, {QStringLiteral("add"), name, retired}) && commit(QStringLiteral("Parent revision"))
        && put(path, "module selected_revision; endmodule\n") && run(svn, wc, {QStringLiteral("delete"), retired})
        && commit(QStringLiteral("Selected change")) && put(path, "module pristine_base; endmodule\n")
        && commit(QStringLiteral("Working-copy BASE")) && put(path, "module dirty_disk; endmodule\n")
        && put(external, "module other_document; endmodule\n"))) { return; }

    app::ShellOptions options;
    options.projectRoot = wc;
    options.stateDir = root + QStringLiteral("/menu-state");
    options.restoreSession = false;
    options.showDefaultPanels = false;
    app::ApplicationShell shell(options);
    shell.setEditorProvider(editor::makeEditCoreProvider());
    workspace::installVcs(shell, {});
    shell.resize(1220, 760);
    shell.show();
    shell.panels()->showPanel(QStringLiteral("vcs"), &shell);
    auto *tabs = shell.findChild<QTabWidget *>(QStringLiteral("vcs-tabs"));
    auto *file = shell.findChild<VcsHistoryPanel *>(QStringLiteral("vcs-history-panel"));
    auto *project = shell.findChild<VcsHistoryPanel *>(QStringLiteral("svn-project-history-panel"));
    auto *pane = shell.editorArea()->activePane();
    if (!check("svn.ui.compare-menu-panels", tabs && file && project && pane && pane->openFile(external))) { return; }
    auto *projectFiles = project->findChild<QTreeWidget *>(QStringLiteral("svn-project-changed-files"));
    auto *fileRevisions = file->findChild<QTreeWidget *>(QStringLiteral("vcs-history-commits"));
    const auto openProjectRevision = [&] {
        tabs->setCurrentWidget(project);
        if (!until([&] { return project->commitRow(QStringLiteral("2")) >= 0; })) { return false; }
        project->selectCommit(QStringLiteral("2"));
        return until([&] { return projectFiles->topLevelItemCount() == 2; });
    };
    if (!check("svn.ui.compare-menu-project-revision", projectFiles && fileRevisions && openProjectRevision())) { return; }
    const auto projectRow = [&] (const QString &title) {
        return projectFiles->findItems(title, Qt::MatchExactly, 1).value(0);
    };
    const auto idle = [&] { return !comparisonPage(shell) && pane->editorWidget(); };
    const auto cancelPopup = [&](QTreeWidget &tree, QTreeWidgetItem *row, const char *id) {
        const auto *original = pane->editorWidget();
        const auto count = pane->tabCount();
        const auto status = shell.statusBar()->currentMessage();
        const auto unchanged = [&] {
            return idle() && pane->editorWidget() == original && pane->tabCount() == count && shell.statusBar()->currentMessage() == status;
        };
        const bool cancelled = chooseHistoryPopup(tree, row, PopupChoice::Cancel, chinese, unchanged);
        QApplication::processEvents();
        check(id, cancelled && unchanged());
    };
    const auto hasSides = [&](const char *expectedLeft, const char *expectedRight, bool rightWritable) {
        return until([&] {
            const auto *left = comparisonDocument(shell, QStringLiteral("compare-left-editor"));
            const auto *right = comparisonDocument(shell, QStringLiteral("compare-right-editor"));
            return left && right && left->text().contains(QString::fromLatin1(expectedLeft))
                && right->text().contains(QString::fromLatin1(expectedRight)) && !left->isReadWrite()
                && right->isReadWrite() == rightWritable;
        });
    };
    const auto comparePopup = [&](QTreeWidget &tree, QTreeWidgetItem *row, PopupChoice action,
                                  const char *left, const char *right, bool writable, const char *id) {
        const bool result = chooseHistoryPopup(tree, row, action, chinese) && hasSides(left, right, writable);
        if (check(id, result)) { capture(*comparisonPage(shell), id); }
        closeComparison(shell);
    };
    cancelPopup(*projectFiles, projectRow(name), "svn.ui.project-popup-opens-and-cancels-without-comparing");
    check("svn.ui.project-popup-no-base-is-disabled", chooseHistoryPopup(*projectFiles, projectRow(retired), PopupChoice::UnavailableBase, chinese, idle)
          && idle());
    comparePopup(*projectFiles, projectRow(name), PopupChoice::Base, "selected_revision", "pristine_base", false, "svn.ui.project-popup-compares-base");
    comparePopup(*projectFiles, projectRow(name), PopupChoice::BeforeChange, "previous_revision", "selected_revision", false, "svn.ui.project-popup-compares-before-change");
    comparePopup(*projectFiles, projectRow(name), PopupChoice::Current, "selected_revision", "dirty_disk", true, "svn.ui.project-popup-compares-disk");

    if (!check("svn.ui.compare-menu-open-editor", pane->openFile(path))) { return; }
    auto *buffer = editor::documentFor(pane->editorWidget());
    if (!check("svn.ui.compare-menu-dirty-editor", buffer && buffer->setText(QStringLiteral("module live_buffer; endmodule\n"))
        && pane->openFile(external))) { return; }
    comparePopup(*projectFiles, projectRow(name), PopupChoice::Current, "selected_revision", "live_buffer", true, "svn.ui.project-popup-compares-nonactive-buffer");
    tabs->setCurrentWidget(file);
    const auto fileRow = [&]() -> QTreeWidgetItem * {
        if (!pane->openFile(path) || !until([&] { return file->commitRow(QStringLiteral("2")) >= 0; })) { return nullptr; }
        return fileRevisions->topLevelItem(file->commitRow(QStringLiteral("2")));
    };
    cancelPopup(*fileRevisions, fileRow(), "svn.ui.file-popup-opens-and-cancels-without-comparing");
    comparePopup(*fileRevisions, fileRow(), PopupChoice::Base, "selected_revision", "pristine_base", false, "svn.ui.file-popup-compares-base");
    comparePopup(*fileRevisions, fileRow(), PopupChoice::BeforeChange, "previous_revision", "selected_revision", false, "svn.ui.file-popup-compares-before-change");
    comparePopup(*fileRevisions, fileRow(), PopupChoice::Current, "selected_revision", "live_buffer", true, "svn.ui.file-popup-compares-buffer");
    if (!chinese) {
        const QString reading = QStringLiteral("Reading SVN revisions…");
        check("svn.ui.file-popup-stale-root-cannot-open-comparison", runDelayedSvn(root, "cat-repository", [&] {
            return chooseHistoryPopup(*fileRevisions, fileRow(), PopupChoice::Base, false) && shell.statusBar()->currentMessage() == reading;
        }, [&] { shell.setProjectRoot(root); }, [&] { return shell.statusBar()->currentMessage() != reading; }) && !comparisonPage(shell));
        if (check("svn.ui.project-popup-reselect-workspace", (shell.setProjectRoot(wc), openProjectRevision()))) {
            check("svn.ui.project-popup-stale-row-cannot-open-comparison", runDelayedSvn(root, "cat-repository", [&] {
                return chooseHistoryPopup(*projectFiles, projectRow(name), PopupChoice::Base, false) && shell.statusBar()->currentMessage() == reading;
            }, [&] { projectFiles->setCurrentItem(projectRow(retired)); }, [&] { return shell.statusBar()->currentMessage() != reading; }) && !comparisonPage(shell));
        }
    }
}

} // namespace

int main(int argc, char **argv)
{
    vedit_runtime_init();
    QApplication app(argc, argv);
    QTranslator chineseCatalog;
    const QString catalogs = qEnvironmentVariable("VEDIT_SVN_ZH_CATALOGS");
    const bool chinese = !catalogs.isEmpty();
    if (chinese && !check("svn.ui.zh-catalog", chineseCatalog.load(QStringLiteral("vedit_zh_CN"), catalogs)
                          && app.installTranslator(&chineseCatalog))) {
        return 1;
    }
    const auto svn = qEnvironmentVariable("VEDIT_SVN_BIN");
    const auto admin = qEnvironmentVariable("VEDIT_SVNADMIN");
    if (svn.isEmpty() || admin.isEmpty()) { std::puts("SVN-WORKBENCH-SKIP configure VEDIT_SVN_BIN and VEDIT_SVNADMIN"); return 77; }
    qputenv("VEDIT_SVN", svn.toUtf8());
    QTemporaryDir fixture;
    const QString root = fixture.path();
    const auto url = QUrl::fromLocalFile(fixture.filePath(QStringLiteral("repo"))).toString(QUrl::FullyEncoded);
    const auto working = fixture.filePath(QStringLiteral("wc"));
    const auto a = working + QStringLiteral("/a space.sv");
    const auto b = working + QStringLiteral("/b.sv");
    if (check("svn.ui.fixture", fixture.isValid() && run(admin, root, {QStringLiteral("create"), QStringLiteral("repo")})
              && run(svn, root, {QStringLiteral("checkout"), QStringLiteral("-q"), url, working})
              && put(a, "module base_a; endmodule\n") && put(b, "module base_b; endmodule\n")
              && run(svn, working, {QStringLiteral("add"), QStringLiteral("a space.sv"), QStringLiteral("b.sv")})
              && run(svn, working, {QStringLiteral("commit"), QStringLiteral("-qm"), QStringLiteral("Initial files")})
              && put(a, "module selected_ui; endmodule\n") && put(b, "module unselected_ui; endmodule\n"))) {
        if (chinese || check("svn.ui.delay-proxy", installSvnDelayProxy(root, svn))) {
            exercise(svn, root, url, chinese);
            exerciseComparisonMenus(svn, admin, root, chinese);
        }
    }
    std::printf("SVN-WORKBENCH failures=%d\n", failures);
    return failures == 0 ? 0 : 1;
}
