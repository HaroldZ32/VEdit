#include "app_shell.h"
#include "command_registry.h"
#include "editor_area.h"
#include "editor_context_menu.h"
#include "integration.h"
#include "jump/jump_registry.h"
#include "ktexteditor_provider.h"
#include "project/project_integration.h"
#include "project/project_model.h"
#include "runtime_init.h"
#include "signal_trace/trace_dialog.h"
#include "settings/settings_client.h"
#include "settings/settings_dialog.h"
#include "settings/settings_keys.h"
#include "settings/settings_panel.h"

#include <KTextEditor/Document>
#include <KTextEditor/View>
#include <QAction>
#include <QApplication>
#include <QByteArrayList>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QHeaderView>
#include <QJsonObject>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QMenu>
#include <QMouseEvent>
#include <QPointer>
#include <QPushButton>
#include <QScreen>
#include <QScrollBar>
#include <QSignalSpy>
#include <QStatusBar>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <algorithm>
#include <memory>
#include <cstdio>

namespace {
using vedit::app::ApplicationShell;
int failures = 0;

bool check(const char *name, bool ok)
{
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", name);
    failures += !ok;
    return ok;
}

bool until(const auto &predicate, qint64 timeoutMs = 8000)
{
    QElapsedTimer timer;
    timer.start();
    while (!predicate() && timer.elapsed() < timeoutMs) {
        QTest::qWait(10);
    }
    return predicate();
}

KTextEditor::View *view(ApplicationShell &shell)
{
    return qobject_cast<KTextEditor::View *>(shell.editorArea()->activePane()->editorWidget());
}

QTreeWidget *tree(ApplicationShell &shell)
{
    for (auto *dialog : shell.findChildren<QDialog *>(QStringLiteral("signal-trace-results"))) {
        if (dialog->isVisible()) {
            return dialog->findChild<QTreeWidget *>();
        }
    }
    return nullptr;
}

bool resultStaysPut(ApplicationShell &shell, const QPointer<QTreeWidget> &results, const QRect &frame)
{
    return results && tree(shell) == results && results->window()->frameGeometry() == frame;
}

QTreeWidgetItem *row(QTreeWidget *tree, const QString &signal, const QString &detail = {})
{
    for (QTreeWidgetItemIterator it(tree); *it; ++it) {
        if ((*it)->text(0) == signal && (*it)->text(1).contains(detail)) {
            return *it;
        }
    }
    return nullptr;
}

QTreeWidgetItem *hop(QTreeWidget *tree, const char *from, const char *to, const char *detail = "")
{
    for (QTreeWidgetItemIterator it(tree); *it; ++it) {
        if ((*it)->parent() && (*it)->text(0) == QLatin1String(from)
            && (*it)->text(1) == QLatin1String(to) && (*it)->text(2).contains(QLatin1String(detail))) {
            return *it;
        }
    }
    return nullptr;
}

QString traceNotice(QTreeWidget *results)
{
    auto *label = results->window()->findChild<QLabel *>(QStringLiteral("signal-trace-notice"));
    return label != nullptr ? label->text() : QString();
}

bool doubleClickSource(QTreeWidget *tree, const QString &location)
{
    QTreeWidgetItem *item = nullptr;
    for (QTreeWidgetItemIterator it(tree); *it; ++it) {
        if ((*it)->parent() && (*it)->text(2) == location) {
            item = *it;
            break;
        }
    }
    if (!item) {
        return false;
    }
    tree->scrollToItem(item);
    const QPoint point = tree->visualItemRect(item).center();
    if (tree->itemAt(point) != item) {
        return false;
    }
    QTest::mouseClick(tree->viewport(), Qt::LeftButton, Qt::NoModifier, point);
    QTest::mouseDClick(tree->viewport(), Qt::LeftButton, Qt::NoModifier, point);
    QCoreApplication::processEvents();
    return true;
}

void pressShortcut(ApplicationShell &shell, Qt::Key key, Qt::KeyboardModifiers modifiers = Qt::NoModifier)
{
    shell.activateWindow();
    view(shell)->setFocus();
    QTest::qWait(20);
    QTest::keyClick(view(shell), key, modifiers);
}

void dragFirstColumn(QTreeWidget *tree)
{
    auto *header = tree->header();
    auto *viewport = header->viewport();
    const QPoint start(header->sectionViewportPosition(0) + header->sectionSize(0) - 1,
                       viewport->height() / 2);
    const QPoint end = start + QPoint(84, 0);
    QTest::mousePress(viewport, Qt::LeftButton, Qt::NoModifier, start);
    QMouseEvent move(QEvent::MouseMove, end, viewport->mapToGlobal(end), Qt::NoButton,
                     Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(viewport, &move);
    QTest::mouseRelease(viewport, Qt::LeftButton, Qt::NoModifier, end);
    QApplication::processEvents();
}

int shortcutRow(QTableWidget *table, const QString &id)
{
    if (table != nullptr) {
        for (int row = 0; row < table->rowCount(); ++row) {
            if (table->item(row, 0)->text().endsWith(QStringLiteral("(%1)").arg(id))) {
                return row;
            }
        }
    }
    return -1;
}

void capture(QTreeWidget *tree, const QString &file)
{
    if (tree && !file.isEmpty()) {
        QWidget *window = tree->window();
        QTest::qWait(60);
        check("xcb screenshot", window->screen()->grabWindow(window->winId()).save(file));
    }
}

void verifyDirectLifetime(ApplicationShell &shell, vedit::workspace::project::ProjectModel &model,
                          QAction *load, const QString &top, const QString &leaf,
                          const QString &screenshot)
{
    check("open top for the direct load chooser", shell.openPaths({top}));
    view(shell)->setCursorPosition({5, 10});
    pressShortcut(shell, Qt::Key_F9);
    if (!check("two direct loads open a chooser", until([&] { return tree(shell); }))) {
        return;
    }
    QPointer<QTreeWidget> results = tree(shell);
    QPointer<QWidget> dialog = results->window();
    auto &jumps = vedit::workspace::jump::Registry::instance();
    const auto before = jumps.deliveredCount();
    const auto hasJumped = [&](quint64 offset, int line) {
        return jumps.deliveredCount() == before + offset && view(shell)->document()->url().toLocalFile() == top
            && view(shell)->cursorPosition() == KTextEditor::Cursor(line, 16);
    };
    const bool opened = shell.openPaths({leaf});
    shell.activateWindow();
    view(shell)->setFocus();
    QTest::qWait(50);
    if (!check("same-project file and focus change keep the chooser", opened && results && tree(shell) == results)) {
        return;
    }
    check("first mouse double-click jumps across files", doubleClickSource(results, QStringLiteral("top.sv:7:17"))
          && hasJumped(1, 6));
    if (!check("first jump keeps the original chooser visible", results && tree(shell) == results)) {
        return;
    }
    capture(results, screenshot);
    check("second mouse double-click jumps from the same chooser", doubleClickSource(results, QStringLiteral("top.sv:8:17"))
          && hasJumped(2, 7) && results && tree(shell) == results);

    model.refresh();
    if (!check("same-project model refresh keeps the chooser", until([&] {
            return !model.isPending() && load->isEnabled();
        }) && results && tree(shell) == results)) {
        return;
    }
    view(shell)->setCursorPosition({5, 10});
    load->trigger();
    check("the next trace dismisses the old chooser at request time", !dialog || !dialog->isVisible());
    if (!check("the next trace opens a new chooser", until([&] {
            return tree(shell) && tree(shell) != results;
        }))) {
        return;
    }
    QPointer<QDialog> replacement = qobject_cast<QDialog *>(tree(shell)->window());
    auto *buttons = replacement->findChild<QDialogButtonBox *>();
    buttons->button(QDialogButtonBox::Close)->click();
    check("Close dismisses and destroys the chooser", until([&] { return !replacement; }) && !tree(shell));
}

bool prepareWidthFixture(const QDir &root)
{
    const QByteArray peer = "module width_peer(input wire a);\n"
                            "  wire forwarded;\n  assign forwarded = a;\nendmodule\n";
    QFile peerFile(root.filePath(QStringLiteral("width_peer.sv")));
    if (!peerFile.open(QIODevice::WriteOnly) || peerFile.write(peer) != peer.size()) {
        return false;
    }
    QFile design(root.filePath(QStringLiteral("width.sv")));
    if (!design.open(QIODevice::WriteOnly)) {
        return false;
    }
    for (const int width : {10, 11, 256, 257}) {
        QByteArray module = "module width_" + QByteArray::number(width)
            + "(input wire src, input wire seed, output wire dst);\n";
        QByteArrayList drivers;
        for (int i = 0; i < width; ++i) {
            const auto index = QByteArray::number(i).rightJustified(3, '0');
            module += "  width_peer u" + index + "(.a(src));\n";
            const auto driver = "d" + index;
            module += "  wire " + driver + ";\n  assign " + driver + " = seed;\n";
            drivers.append(driver);
        }
        module += "  assign dst = |{" + drivers.join(", ") + "};\nendmodule\n";
        if (design.write(module) != module.size()) {
            return false;
        }
    }
    QByteArray split = "module width_12(input wire src);\n"
                       "  wire left, right;\n  assign left = src;\n  assign right = src;\n";
    for (int i = 0; i < 11; ++i) {
        split += "  width_peer u" + QByteArray::number(i) + "(.a(" + (i < 6 ? "left" : "right") + "));\n";
    }
    split += "endmodule\n";
    if (design.write(split) != split.size()) {
        return false;
    }
    QFile peers(root.filePath(QStringLiteral("jump_peers.sv")));
    const QByteArray jumpFixture = R"(module jump_direct(input wire a, input wire b, output wire out);
  assign out = a & b;
endmodule
module jump_terminal(output wire q);
  assign q = '0;
endmodule
module jump_top(output wire a, output wire b);
  jump_terminal u09(.q(a));
  jump_terminal u17(.q(b));
endmodule
)";
    if (!peers.open(QIODevice::WriteOnly) || peers.write(jumpFixture) != jumpFixture.size()) {
        return false;
    }
    QFile filelist(root.filePath(QStringLiteral("sources.f")));
    const QByteArray entries = "width.sv\nwidth_peer.sv\njump_peers.sv\n";
    return filelist.open(QIODevice::Append) && filelist.write(entries) == entries.size();
}

bool placeOnWidthPort(ApplicationShell &shell, const QString &design, int width, const QString &port)
{
    if (!shell.openPaths({design})) {
        return false;
    }
    auto *editor = view(shell);
    const auto prefix = QStringLiteral("module width_%1(").arg(width);
    for (int line = 0; line < editor->document()->lines(); ++line) {
        const auto text = editor->document()->line(line);
        if (text.startsWith(prefix)) {
            const auto column = text.indexOf(port, prefix.size());
            if (column >= 0) {
                editor->setCursorPosition({line, static_cast<int>(column)});
                return true;
            }
        }
    }
    return false;
}

void verifyWidthBoundary(ApplicationShell &shell, const QDir &root, const QStringList &args)
{
    const auto design = root.filePath(QStringLiteral("width.sv"));
    const auto peer = root.filePath(QStringLiteral("width_peer.sv"));
    for (const int width : {10, 11, 256, 257}) {
        if (!check("place cursor on fan-out source", placeOnWidthPort(shell, design, width, QStringLiteral("src")))) {
            return;
        }
        pressShortcut(shell, Qt::Key_F9, Qt::ShiftModifier);
        if (!check("load chain opens for fan-out", until([&] { return tree(shell); }))) {
            return;
        }
        auto *results = tree(shell);
        auto *group = results->topLevelItem(0);
        const int displayed = std::min(width, 256);
        if (!check("load chain shows the expected number of endpoints", group != nullptr
                   && group->childCount() == displayed)) {
            results->window()->close();
            return;
        }
        const auto notice = traceNotice(results);
        check("layer width determines whether the load chain expands", group->child(0)->childCount() == (width == 10 ? 1 : 0));
        if (width == 10) {
            check("width 10 expands without a stop notice", notice.isEmpty());
        } else if (width <= 256) {
            check("complete width stop explicitly shows the whole layer", notice.contains(QStringLiteral("Stopped at hop 1"))
                  && notice.contains(QStringLiteral("All endpoints at this hop are shown")));
        } else {
            check("truncated width stop explicitly reports omitted endpoints", notice.contains(QStringLiteral("Stopped at hop 1"))
                  && notice.contains(QStringLiteral("Showing 256 endpoints"))
                  && notice.contains(QStringLiteral("More endpoints exist")));
        }
        if (width >= 256) {
            const auto endpoints = [](const QTreeWidgetItem *parent) {
                QStringList names;
                for (int i = 0; i < parent->childCount(); ++i) {
                    names.append(parent->child(i)->text(1));
                }
                return names;
            };
            const auto displayedEndpoints = endpoints(group);
            auto uniqueEndpoints = displayedEndpoints;
            check("each displayed load endpoint has a distinct instance", uniqueEndpoints.removeDuplicates() == 0);
            check("every displayed load endpoint has a source position", [&] {
                for (int i = 0; i < group->childCount(); ++i) {
                    if (group->child(i)->text(3) != QStringLiteral("width_peer.sv:1:30")) {
                        return false;
                    }
                }
                return true;
            }());
            auto *last = group->child(displayed - 1);
            const QString lastEndpoint = last->text(1);
            const auto row = results->visualItemRect(last);
            check("last displayed endpoint starts outside the viewport", row.isEmpty()
                  || !results->viewport()->rect().intersects(row));
            results->scrollToItem(last);
            QCoreApplication::processEvents();
            const auto endpointPoint = results->visualItemRect(last).center();
            check("last displayed endpoint scrolls into view", results->verticalScrollBar()->value() > 0
                  && results->itemAt(endpointPoint) == last);
            capture(results, args.value(width == 256 ? 8 : 9));
            QTest::mouseClick(results->viewport(), Qt::LeftButton, Qt::NoModifier, endpointPoint);
            QTest::mouseDClick(results->viewport(), Qt::LeftButton, Qt::NoModifier, endpointPoint);
            check("last displayed load endpoint jumps to the peer declaration in another file",
                  view(shell)->document()->url().toLocalFile() == peer
                  && view(shell)->cursorPosition() == KTextEditor::Cursor(0, 29));
            pressShortcut(shell, Qt::Key_F9, Qt::ShiftModifier);
            if (!check("restart from a shared declaration selects the exact instance", until([&] { return tree(shell); })
                       && tree(shell)->topLevelItemCount() == 1
                       && tree(shell)->topLevelItem(0)->text(0) == lastEndpoint
                       && tree(shell)->topLevelItem(0)->childCount() == 1
                       && tree(shell)->topLevelItem(0)->child(0)->text(1)
                           == lastEndpoint.chopped(1) + QStringLiteral("forwarded"))) {
                return;
            }
            tree(shell)->window()->close();
            placeOnWidthPort(shell, design, width, QStringLiteral("src"));
            pressShortcut(shell, Qt::Key_F9, Qt::ShiftModifier);
            if (!check("replayed width result returns the same endpoint prefix", until([&] { return tree(shell); })
                       && endpoints(tree(shell)->topLevelItem(0)) == displayedEndpoints)) {
                return;
            }
        }
        tree(shell)->window()->close();
    }

    if (!check("place cursor on split fan-out", placeOnWidthPort(shell, design, 12, QStringLiteral("src")))) {
        return;
    }
    pressShortcut(shell, Qt::Key_F9, Qt::ShiftModifier);
    if (!check("load chain opens for split fan-out", until([&] { return tree(shell); }))) {
        return;
    }
    auto *left = hop(tree(shell), "width_12.src", "width_12.left");
    auto *right = hop(tree(shell), "width_12.src", "width_12.right");
    check("two parents show all 11 endpoints and stop at hop 2", left && right
          && left->childCount() == 6 && right->childCount() == 5
          && left->child(0)->childCount() == 0 && right->child(0)->childCount() == 0
          && traceNotice(tree(shell)).contains(QStringLiteral("Stopped at hop 2"))
          && traceNotice(tree(shell)).contains(QStringLiteral("All endpoints at this hop are shown")));
    tree(shell)->window()->close();

    if (!check("place cursor on fan-in destination", placeOnWidthPort(shell, design, 257, QStringLiteral("dst")))) {
        return;
    }
    pressShortcut(shell, Qt::Key_F7, Qt::ShiftModifier);
    if (!check("driver chain reports 256 displayed and more endpoints", until([&] { return tree(shell); })
               && tree(shell)->topLevelItem(0)->childCount() == 256
               && traceNotice(tree(shell)).contains(QStringLiteral("Stopped at hop 1"))
               && traceNotice(tree(shell)).contains(QStringLiteral("More endpoints exist")))) {
        return;
    }
    auto *lastDriver = tree(shell)->topLevelItem(0)->child(255);
    const auto driverPath = lastDriver->text(0);
    tree(shell)->scrollToItem(lastDriver);
    tree(shell)->setCurrentItem(lastDriver);
    QTest::keyClick(tree(shell), Qt::Key_Return);
    const auto cursor = view(shell)->cursorPosition();
    const auto driverToken = driverPath.section(QLatin1Char('.'), -1);
    check("last displayed driver endpoint jumps to its declaration", view(shell)->document()->url().toLocalFile() == design
          && view(shell)->document()->line(cursor.line()).mid(cursor.column()) == driverToken + QLatin1Char(';'));
    pressShortcut(shell, Qt::Key_F7, Qt::ShiftModifier);
    if (!check("driver chain restarts from the last displayed endpoint", until([&] { return tree(shell); })
               && tree(shell)->topLevelItem(0)->text(0) == driverPath
               && tree(shell)->topLevelItem(0)->childCount() == 1
               && tree(shell)->topLevelItem(0)->child(0)->text(0) == QStringLiteral("width_257.seed"))) {
        return;
    }
    tree(shell)->window()->close();
    placeOnWidthPort(shell, design, 257, QStringLiteral("dst"));
    pressShortcut(shell, Qt::Key_F7);
    if (!check("direct driver trace reports truncation without a chain stop", until([&] { return tree(shell); })
               && tree(shell)->topLevelItem(0)->childCount() == 256
               && traceNotice(tree(shell)) == QStringLiteral("Showing 256 endpoints. More endpoints exist."))) {
        return;
    }
    capture(tree(shell), args.value(10));
    tree(shell)->window()->close();
}

void verifySameLocationAndTerminalJump(ApplicationShell &shell, const QDir &root)
{
    const auto design = root.filePath(QStringLiteral("jump_peers.sv"));
    if (!check("open same-location trace fixture", shell.openPaths({design}))) {
        return;
    }
    const auto out = view(shell)->document()->line(0).indexOf(QStringLiteral("out)"));
    view(shell)->setCursorPosition({0, static_cast<int>(out)});
    auto &jumps = vedit::workspace::jump::Registry::instance();
    const auto before = jumps.deliveredCount();
    pressShortcut(shell, Qt::Key_F7);
    check("two driver peers at the same instance assignment auto-jump once", until([&] {
        return jumps.deliveredCount() > before || tree(shell) != nullptr;
    }) && jumps.deliveredCount() == before + 1 && !tree(shell)
        && view(shell)->cursorPosition() == KTextEditor::Cursor(1, 9));
    view(shell)->setCursorPosition({0, static_cast<int>(out)});
    pressShortcut(shell, Qt::Key_F7, Qt::ShiftModifier);
    if (!check("the driver chain preserves both same-location peers", until([&] { return tree(shell); })
               && hop(tree(shell), "jump_direct.a", "jump_direct.out")
               && hop(tree(shell), "jump_direct.b", "jump_direct.out"))) {
        return;
    }
    tree(shell)->window()->close();

    const auto q = view(shell)->document()->line(3).indexOf(QStringLiteral("q)"));
    view(shell)->setCursorPosition({3, static_cast<int>(q)});
    pressShortcut(shell, Qt::Key_F7);
    if (!check("the same direct target position in two instances keeps the chooser", until([&] { return tree(shell); })
               && tree(shell)->topLevelItemCount() == 2
               && tree(shell)->topLevelItem(0)->child(0)->text(2) == QStringLiteral("jump_peers.sv:5:10")
               && tree(shell)->topLevelItem(1)->child(0)->text(2) == QStringLiteral("jump_peers.sv:5:10"))) {
        return;
    }
    tree(shell)->window()->close();
    pressShortcut(shell, Qt::Key_F7, Qt::ShiftModifier);
    if (!check("terminal driver chain opens for both instances", until([&] { return tree(shell); }))) {
        return;
    }
    auto *terminal = hop(tree(shell), "No upstream signal identified", "jump_top.u17.q", "assign");
    if (!check("selected instance has a navigable terminal row", terminal != nullptr)) {
        return;
    }
    tree(shell)->setCurrentItem(terminal);
    QTest::keyClick(tree(shell), Qt::Key_Return);
    check("terminal activation goes to the shared assignment", view(shell)->cursorPosition() == KTextEditor::Cursor(4, 9));
    pressShortcut(shell, Qt::Key_F7, Qt::ShiftModifier);
    if (!check("restarting on terminal assignment locks to the selected u17 instance", until([&] { return tree(shell); })
               && tree(shell)->topLevelItemCount() == 1
               && tree(shell)->topLevelItem(0)->text(0) == QStringLiteral("jump_top.u17.q")
               && hop(tree(shell), "No upstream signal identified", "jump_top.u17.q", "assign"))) {
        return;
    }
    tree(shell)->window()->close();
}

bool prepareOversizeFixture(const QDir &root, bool deep, int stubFiles)
{
    QFile noise(root.filePath(QStringLiteral("noise.sv")));
    if (!noise.open(QIODevice::WriteOnly)) {
        return {};
    }
    for (int i = 0; i < 1000; ++i) {
        QByteArray module = "module noise_" + QByteArray::number(i)
            + " (input logic clk, input logic [7:0] d, output logic [7:0] q);\n"
              "  logic [7:0] acc;\n  always_ff @(posedge clk) acc <= d;\n  assign q = acc;\n";
        for (int signal = 0; signal < 20; ++signal) {
            const auto id = QByteArray::number(signal);
            module += "  wire [7:0] n" + id + ";\n  assign n" + id + " = d ^ 8'd" + id + ";\n";
        }
        if (i % 10 != 0) {
            module += "  noise_" + QByteArray::number(i - 1) + " child (.clk(clk), .d(d ^ 8'd1), .q());\n";
        }
        module += "endmodule\n";
        if (noise.write(module) != module.size()) {
            return {};
        }
    }
    if (deep) {
        constexpr int layers = 64;
        for (int i = 0; i < layers; ++i) {
            QByteArray module = "module depth_" + QByteArray::number(i) + ";\n";
            if (i > 0) {
                module += "  depth_" + QByteArray::number(i - 1) + " nested();\n";
            }
            module += "endmodule\n";
            if (noise.write(module) != module.size()) {
                return {};
            }
        }
    }
    noise.close();
    QFile filelist(root.filePath(QStringLiteral("sources.f")));
    if (!filelist.open(QIODevice::Append) || filelist.write("noise.sv\n") != 9) {
        return {};
    }
    for (int i = 0; i < stubFiles; ++i) {
        const auto name = QStringLiteral("stub_%1.sv").arg(i);
        QFile stub(root.filePath(name));
        const auto entry = name.toUtf8() + '\n';
        if (!stub.open(QIODevice::WriteOnly) || stub.write("// empty source\n") != 16
            || filelist.write(entry) != entry.size()) {
            return {};
        }
    }
    filelist.close();
    return true;
}

QString traceCompilerWrapper(const QDir &root, const QString &slang)
{
    // Read the size of the actual trace dump while its temp file is still alive.
    // Catalog invocations have no --Mall and do not contribute to the count.
    QFile wrapper(root.filePath(QStringLiteral("trace-slang")));
    const QByteArray script = R"(#!/bin/sh
previous=
for argument do
    case "$previous" in
        --ast-json) output=$argument ;;
        --Mall) trace=yes ;;
    esac
    previous=$argument
done
if [ "$trace" = yes ]; then
    probe_dir=${VEDIT_TRACE_TEST_SIZES%/*}
    if [ -f "$probe_dir/hold-trace" ]; then
        printf '%s\n' "$$" > "$probe_dir/held-trace-pid"
        exec sleep 30
    fi
    if [ -s "$probe_dir/held-trace-pid" ]; then
        read -r stale < "$probe_dir/held-trace-pid"
        if kill -0 "$stale" 2>/dev/null; then
            : > "$probe_dir/trace-overlap"
        fi
    fi
fi
"$VEDIT_TRACE_TEST_SLANG" "$@"
result=$?
if [ "$trace" = yes ] && [ -f "$output" ]; then
    wc -c < "$output" >> "$VEDIT_TRACE_TEST_SIZES"
    if [ -f "$probe_dir/hold-ast" ]; then
        : > "$probe_dir/ast-held"
        while [ ! -f "$probe_dir/release-ast" ]; do
            sleep 0.02
        done
    fi
    if [ -f "$probe_dir/fail-trace" ]; then
        exit 61
    fi
fi
exit "$result"
)";
    if (!wrapper.open(QIODevice::WriteOnly) || wrapper.write(script) != script.size()) {
        return {};
    }
    wrapper.close();
    if (!wrapper.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner)) {
        return {};
    }
    qputenv("VEDIT_TRACE_TEST_SLANG", QFile::encodeName(QFileInfo(slang).absoluteFilePath()));
    qputenv("VEDIT_TRACE_TEST_SIZES", QFile::encodeName(root.filePath(QStringLiteral("trace-sizes"))));
    return wrapper.fileName();
}

bool refreshProject(ApplicationShell &shell)
{
    auto *refresh = shell.findChild<QPushButton *>(QStringLiteral("project-refresh"));
    if (!refresh || !refresh->isEnabled()) {
        return false;
    }
    refresh->click();
    return true;
}

bool nestTraceFilelist(const QDir &root)
{
    QFile outer(root.filePath(QStringLiteral("sources.f")));
    if (!outer.copy(root.filePath(QStringLiteral("nested.f")))
        || !outer.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }
    return outer.write("-f nested.f\n") == 12;
}

void verifyFilelistRefresh(ApplicationShell &shell, const QDir &root,
                           vedit::workspace::project::ProjectModel &model)
{
    auto *load = shell.commands()->action(QStringLiteral("signal.trace.load.chain"));
    if (!check("filelist watcher test starts with a fresh snapshot",
               !load->toolTip().contains(QStringLiteral("previous saved snapshot")))) {
        return;
    }
    QSignalSpy expansions(&model, &vedit::workspace::project::ProjectModel::refreshFinished);
    const auto appendSource = [&](const QString &name) {
        QFile hdl(root.filePath(name));
        QFile nested(root.filePath(QStringLiteral("nested.f")));
        const QByteArray entry = '\n' + name.toUtf8() + '\n';
        const QByteArray text("// Included after Refresh.\n");
        return hdl.open(QIODevice::WriteOnly) && hdl.write(text) == text.size()
            && nested.open(QIODevice::Append) && nested.write(entry) == entry.size();
    };
    const QString extra = QStringLiteral("refresh_only.sv");
    const QString racing = QStringLiteral("racing.sv");
    if (!check("write a saved nested filelist change", appendSource(extra))) {
        return;
    }
    check("nested filelist marks the saved snapshot stale without re-expanding the project", until([&] {
        return load->toolTip().contains(QStringLiteral("previous saved snapshot"));
    }) && expansions.isEmpty() && !model.isPending() && !model.files().contains(root.filePath(extra)));

    const auto cacheNames = QDir(shell.stateDirectory() + QStringLiteral("/signal-trace")).entryInfoList(QDir::Files);
    const auto cacheBytes = [&] {
        if (cacheNames.size() != 1) {
            return QByteArray{};
        }
        QFile cache(cacheNames.first().absoluteFilePath());
        return cache.open(QIODevice::ReadOnly) ? cache.readAll() : QByteArray{};
    };
    const auto previous = cacheBytes();
    const auto selected = shell.property("vedit.diagnostics.toolchainSlang").toString();
    const auto wrapper = root.filePath(QStringLiteral("trace-slang"));
    std::printf("held trace compiler selected='%s' wrapper='%s'\n", qPrintable(selected), qPrintable(wrapper));
    if (!check("Preferences preserves the trace compiler wrapper for the nested filelist race", selected == wrapper)) {
        return;
    }
    QFile hold(root.filePath(QStringLiteral("hold-ast")));
    QFile release(root.filePath(QStringLiteral("release-ast")));
    const auto mark = [](QFile &file) {
        const bool ok = file.open(QIODevice::WriteOnly);
        file.close();
        return ok;
    };
    if (!check("compiler reaches the held AST using the expanded nested filelist", !previous.isEmpty()
               && mark(hold) && refreshProject(shell) && until([&] {
                   return root.exists(QStringLiteral("ast-held")) && model.files().contains(root.filePath(extra));
               }))) {
        mark(release);
        return;
    }
    check("change the nested filelist after its operands were read", appendSource(racing));
    check("release the held AST", mark(release));
    check("reject the raced tree and retain the old active snapshot and cache", until([&] {
        return load->toolTip().contains(QStringLiteral("Project inputs changed during analysis."));
    }) && load->isEnabled() && cacheBytes() == previous && !model.files().contains(root.filePath(racing)));
    check("explicit Refresh adopts the saved nested entries and rebuilds the index", refreshProject(shell)
          && until([&] {
              return model.files().contains(root.filePath(racing)) && shell.statusBar()->currentMessage()
                  .contains(QStringLiteral("Project signal index is ready.")) && cacheBytes() != previous;
          }));
}

void verifyStaleCursorToken(ApplicationShell &shell, const QString &top, QAction *driver)
{
    if (!check("open saved top to test a same-column token change", shell.openPaths({top}))) {
        return;
    }
    auto *document = view(shell)->document();
    const auto oldLine = document->line(1);
    auto changedLine = oldLine;
    changedLine.replace(QStringLiteral("first"), QStringLiteral("fifth"));
    const KTextEditor::Range line{1, 0, 1, static_cast<int>(oldLine.size())};
    if (check("save a different token at the original trace coordinates", changedLine != oldLine
              && document->replaceText(line, changedLine) && shell.saveActiveDocument())) {
        view(shell)->setCursorPosition({1, 7});
        driver->trigger();
        check("stale source token does not navigate to the other signal", until([&] {
            return shell.statusBar()->currentMessage().contains(QStringLiteral("differs from the saved snapshot"));
        }) && view(shell)->document() == document && view(shell)->cursorPosition() == KTextEditor::Cursor(1, 7));
        check("restore the original saved source token", document->replaceText(line, oldLine)
              && shell.saveActiveDocument());
    }
}

void verifyDeferredTraceEdit(ApplicationShell &shell, const QDir &root, QAction *driver)
{
    const auto top = root.filePath(QStringLiteral("top.sv"));
    if (!check("open saved top before a deferred trace", shell.openPaths({top}))) {
        return;
    }
    QFile hold(root.filePath(QStringLiteral("hold-ast")));
    QFile held(root.filePath(QStringLiteral("ast-held")));
    QFile release(root.filePath(QStringLiteral("release-ast")));
    const auto mark = [](QFile &file) {
        const bool ok = file.open(QIODevice::WriteOnly);
        file.close();
        return ok;
    };
    if (!check("hold the refresh after its real AST was written", mark(hold) && refreshProject(shell)
               && until([&] { return held.exists() && driver->isEnabled(); }))) {
        mark(release);
        return;
    }
    auto *editor = view(shell);
    auto *document = editor->document();
    const auto before = document->line(1);
    auto changed = before;
    changed.replace(QStringLiteral("first"), QStringLiteral("fifth"));
    const KTextEditor::Cursor caret(1, 7);
    const KTextEditor::Range line{1, 0, 1, static_cast<int>(before.size())};
    editor->setCursorPosition(caret);
    driver->trigger();
    check("trace request waits while Refresh is held", !tree(shell)
          && shell.statusBar()->currentMessage().contains(QStringLiteral("Trace request is waiting for the signal index")));
    check("save the changed token at the same caret while the trace waits", changed != before
          && document->replaceText(line, changed) && shell.saveActiveDocument());
    editor->setCursorPosition(caret);
    check("let the held refresh finish", mark(release));
    check("deferred result is discarded after a saved same-caret edit", until([&] {
        return view(shell) != editor || shell.statusBar()->currentMessage().contains(QStringLiteral("Signal trace discarded"));
    }) && view(shell) == editor && editor->cursorPosition() == caret && !tree(shell));
    check("remove the held refresh markers", hold.remove() && held.remove() && release.remove());
    check("restore the saved token after the deferred trace", shell.openPaths({top})
          && document->replaceText(line, before) && shell.saveActiveDocument());
    check("refresh the restored source", refreshProject(shell) && until([&] {
        return shell.statusBar()->currentMessage().contains(QStringLiteral("Project signal index is ready."));
    }));
}

void verifyOmittedWidthNotice(ApplicationShell &shell)
{
    const QJsonObject answer{{QStringLiteral("stopReason"), QStringLiteral("width")},
                             {QStringLiteral("stopDepth"), 1},
                             {QStringLiteral("layerWidth"), 11},
                             {QStringLiteral("moreMatches"), true}};
    auto *dialog = vedit::workspace::signal_trace::showResults(&shell, QStringLiteral("Trace notice test"),
                                                             answer, true, {}, {});
    const auto notice = traceNotice(dialog->findChild<QTreeWidget *>());
    check("width notice qualifies the sample when signal instances were omitted",
          notice.contains(QStringLiteral("11 endpoints from the sampled signal instances"))
          && notice.contains(QStringLiteral("More signal instances match"))
          && !notice.contains(QStringLiteral("All endpoints at this hop are shown")));
    dialog->close();
}

int verifyLargeSavedSnapshot(ApplicationShell &shell, const QDir &root, QAction *driver)
{
    const auto top = root.filePath(QStringLiteral("top.sv"));
    const auto leaf = root.filePath(QStringLiteral("leaf.sv"));
    const auto request = [&] {
        if (!shell.openPaths({top})) {
            return false;
        }
        view(shell)->setCursorPosition({1, 7});
        driver->trigger();
        return true;
    };
    const auto atLeaf = [&] { return view(shell)->document()->url().toLocalFile() == leaf; };
    const auto atLine = [&](int line) {
        return atLeaf() && view(shell)->cursorPosition() == KTextEditor::Cursor(line - 1, 56);
    };
    const auto shiftLeaf = [&] {
        auto *pane = shell.editorArea()->activePane();
        const int index = pane->tabIndexForPath(leaf);
        if (index >= 0 && !pane->closeTab(index)) {
            return false;
        }
        QFile source(leaf);
        if (!source.open(QIODevice::ReadOnly)) {
            return false;
        }
        const QByteArray updated = "// inserted before the output declaration to move its saved location\n" + source.readAll();
        source.close();
        return source.open(QIODevice::WriteOnly | QIODevice::Truncate)
            && source.write(updated) == updated.size() && source.flush();
    };
    const auto mark = [&](const QString &name) {
        QFile file(root.filePath(name));
        return file.open(QIODevice::WriteOnly);
    };
    const auto ready = [&] {
        return shell.statusBar()->currentMessage().contains(QStringLiteral("Project signal index is ready."));
    };
    if (!check("import prepares the 4104-file snapshot without a trace action", until(ready, 20000))
        || !check("first request reaches saved leaf.sv:1:57", request() && until([&] { return atLine(1); }))
        || !check("edit a saved source", shiftLeaf())
        || !check("second request keeps saved leaf.sv:1:57", request() && until([&] { return atLine(1); }))) {
        return 1;
    }
    if (!check("hold a fresh AST during explicit Refresh", mark(QStringLiteral("hold-ast"))
               && refreshProject(shell) && until([&] { return root.exists(QStringLiteral("ast-held")); }))) {
        mark(QStringLiteral("release-ast"));
        return 1;
    }
    check("edit a source while refreshed data is pending", shiftLeaf());
    check("release the result after the external edit", mark(QStringLiteral("release-ast")));
    const auto inputsChanged = [&] {
        return shell.statusBar()->currentMessage().contains(QStringLiteral("Project inputs changed during analysis."));
    };
    check("reject the inconsistent rebuild and keep the old generation", until(inputsChanged)
          && request() && until([&] { return atLine(1); }));
    QElapsedTimer clock;
    clock.start();
    check("explicit refresh after the failed rebuild", refreshProject(shell) && until(ready, 20000));
    std::printf("saved trace refresh files=4104 elapsed_ms=%lld\n", static_cast<long long>(clock.elapsed()));
    check("refreshed request reaches leaf.sv:3:57", request() && until([&] { return atLine(3); }));
    QFile count(root.filePath(QStringLiteral("trace-sizes")));
    check("only import and the two explicit refreshes elaborate", count.open(QIODevice::ReadOnly)
          && count.readAll().count('\n') == 3);
    return failures != 0;
}

int verifyOversize(std::unique_ptr<ApplicationShell> &owner, const QDir &root,
                   QAction *driver, QAction *load, QAction *loads)
{
    auto &shell = *owner;
    const auto top = root.filePath(QStringLiteral("top.sv"));
    const auto leaf = root.filePath(QStringLiteral("leaf.sv"));
    QTimer heartbeat;
    QElapsedTimer clock;
    qint64 previous = 0;
    qint64 longestGap = 0;
    int beats = 0;
    QObject::connect(&heartbeat, &QTimer::timeout, &heartbeat, [&] {
        const auto now = clock.elapsed();
        longestGap = std::max(longestGap, now - previous);
        previous = now;
        ++beats;
    });
    const auto traceFailed = [&] {
        const QString status = shell.statusBar()->currentMessage();
        return status.startsWith(QStringLiteral("Signal tracing failed."))
            || status.startsWith(QStringLiteral("Could not start signal tracing."));
    };
    const auto atDriver = [&] {
        return view(shell)->document()->url().toLocalFile() == leaf
            && view(shell)->cursorPosition() == KTextEditor::Cursor(0, 56);
    };
    const auto atLoad = [&] {
        return view(shell)->document()->url().toLocalFile() == top
            && view(shell)->cursorPosition() == KTextEditor::Cursor(5, 18);
    };
    view(shell)->setCursorPosition({1, 7});
    clock.start();
    heartbeat.start(10);
    driver->trigger();
    until([&] { return atDriver() || traceFailed(); }, 20000);
    heartbeat.stop();
    std::printf("oversize cold action elapsed_ms=%lld event_ticks=%d max_gap_ms=%lld\n",
                static_cast<long long>(clock.elapsed()), beats, static_cast<long long>(longestGap));
    if (!check("oversize driver jumps to leaf.sv:1:57", atDriver())) {
        std::printf("driver status: %s\n", qPrintable(shell.statusBar()->currentMessage()));
    }
    if (!shell.openPaths({top})) {
        return 1;
    }
    view(shell)->setCursorPosition({1, 7});
    clock.restart();
    load->trigger();
    until([&] { return atLoad() || traceFailed(); }, 20000);
    if (!check("oversize load jumps to top.sv:6:19", atLoad())) {
        std::printf("load status: %s\n", qPrintable(shell.statusBar()->currentMessage()));
    }
    std::printf("oversize warm action elapsed_ms=%lld\n", static_cast<long long>(clock.elapsed()));
    QFile sizes(root.filePath(QStringLiteral("trace-sizes")));
    if (!check("measure the real trace AST", sizes.open(QIODevice::ReadOnly))) {
        return 1;
    }
    const auto bytes = sizes.readLine().trimmed().toLongLong();
    std::printf("oversize trace ast_bytes=%lld\n", static_cast<long long>(bytes));
    check("compiled trace AST exceeds 96 MiB", bytes > 100663296);
    check("driver and load reuse one elaboration", sizes.atEnd());
    if (!sizes.atEnd()) {
        std::printf("retry trace ast_bytes=%lld\n", sizes.readLine().trimmed().toLongLong());
    }
    sizes.close();
    if (failures != 0) {
        return 1;
    }

    const auto changeSource = [&leaf] {
        QFile input(leaf);
        return input.open(QIODevice::Append) && input.write("\n") == 1 && input.flush();
    };
    view(shell)->setCursorPosition({1, 7});
    loads->trigger();
    if (!check("cached trace shows its result before invalidation", until([&] { return tree(shell); }))) {
        return 1;
    }
    check("cached chain does not elaborate again", sizes.open(QIODevice::ReadOnly)
          && sizes.readLine().trimmed().toLongLong() == bytes && sizes.atEnd());
    sizes.close();
    const QPointer<QTreeWidget> shown = tree(shell);
    const QRect originalFrame = shown->window()->frameGeometry();
    const bool sourceEdited = changeSource();
    QTest::qWait(150);
    check("source edit keeps the large trace window in place", sourceEdited
          && resultStaysPut(shell, shown, originalFrame));

    QFile hold(root.filePath(QStringLiteral("hold-trace")));
    if (!hold.open(QIODevice::WriteOnly)) {
        return 1;
    }
    hold.close();
    view(shell)->setCursorPosition({1, 7});
    loads->trigger();
    check("new request dismisses the shown large trace", !tree(shell));
    QFile heldPid(root.filePath(QStringLiteral("held-trace-pid")));
    if (!check("saved edit keeps queries hot with no compiler restart", until([&] { return tree(shell); })
               && !heldPid.exists())) {
        return 1;
    }
    if (!check("explicit Refresh starts the controlled compiler", refreshProject(shell)
               && until([&] { return heldPid.size() > 0; }))) {
        return 1;
    }
    if (!heldPid.open(QIODevice::ReadOnly) || !hold.remove()) {
        return 1;
    }
    const auto process = QStringLiteral("/proc/") + QString::fromUtf8(heldPid.readAll().trimmed());
    clock.restart();
    if (!check("a second Refresh supersedes the first without replacing its chooser", refreshProject(shell)
               && until([&] { return !QFileInfo::exists(process) && driver->isEnabled(); }) && tree(shell))) {
        return 1;
    }
    driver->trigger();
    check("replacement trace returns the driver", until([&] {
        return view(shell)->document()->url().toLocalFile() == leaf
            && view(shell)->cursorPosition() == KTextEditor::Cursor(0, 56);
    }, 20000));
    std::printf("oversize replacement elapsed_ms=%lld\n", static_cast<long long>(clock.elapsed()));
    check("stale compiler exited before replacement started", !QFileInfo::exists(process)
          && !root.exists(QStringLiteral("trace-overlap")));

    clock.restart();
    owner.reset();
    std::printf("oversize window destruction elapsed_ms=%lld\n", static_cast<long long>(clock.elapsed()));
    return failures != 0;
}
}

int main(int argc, char **argv)
{
    vedit_runtime_init();
    QApplication app(argc, argv);
    const auto args = app.arguments();
    if (args.size() < 3 || !QFileInfo(args[2]).isExecutable()) {
        std::printf("SKIP: real pinned slang binary required\n");
        return 77;
    }
    QTemporaryDir project;
    QTemporaryDir state;
    const QDir source(args[1]);
    const QDir root(project.path());
    for (const auto &name : {"sources.f", "top.sv", "leaf.sv", "cap.sv"}) {
        if (!QFile::copy(source.filePath(QString::fromLatin1(name)), root.filePath(QString::fromLatin1(name)))) {
            return 1;
        }
    }
    const auto mode = args.value(3);
    const bool deep = mode == QStringLiteral("--deep");
    const bool uncached = mode == QStringLiteral("--uncached");
    const bool partial = mode == QStringLiteral("--partial");
    int stubFiles = 0;
    if (uncached) {
        stubFiles = 4100;
    } else if (mode == QStringLiteral("--many-files")) {
        stubFiles = 2100;
    }
    const bool oversize = deep || stubFiles != 0 || mode == QStringLiteral("--oversize");
    if (!oversize && !check("prepare width-boundary fixture", prepareWidthFixture(root))) {
        return 1;
    }
    if (oversize && !prepareOversizeFixture(root, deep, stubFiles)) {
        return 1;
    }
    const auto traceSlang = traceCompilerWrapper(root, args[2]);
    if (traceSlang.isEmpty() || !nestTraceFilelist(root)) {
        std::printf("could not prepare trace fixture\n");
        return 1;
    }
    const auto settingsPath = state.filePath(QStringLiteral("settings.toml"));
    {
        using namespace vedit::workspace::settings;
        bool saved = false;
        SettingsClient settings(settingsPath);
        settings.save({{QString::fromLatin1(keys::kSlang), traceSlang}},
                      [&](bool ok, const QString &error) {
                          saved = ok;
                          if (!ok) {
                              std::printf("could not save trace compiler setting: %s\n", qPrintable(error));
                          }
                      });
        if (!check("persist the trace compiler wrapper in the test profile", settings.flush() && saved)) {
            return 1;
        }
    }
    vedit::app::ShellOptions options;
    options.projectRoot = project.path();
    options.stateDir = state.path();
    options.restoreSession = false;
    options.deferSessionRestore = true;
    options.showDefaultPanels = false;
    auto ownedShell = std::make_unique<ApplicationShell>(options);
    auto &shell = *ownedShell;
    shell.setEditorProvider(vedit::editor::makeEditCoreProvider());
    vedit::workspace::installPanels(shell, {options.projectRoot, options.stateDir, true});
    shell.startSession();
    shell.show();
    if (!check("startup selects the trace compiler from the test profile", until([&] {
            return shell.property("vedit.diagnostics.toolchainSlang").toString() == traceSlang;
        }))) {
        return 1;
    }
    const auto top = root.filePath(QStringLiteral("top.sv"));
    const auto leaf = root.filePath(QStringLiteral("leaf.sv"));
    if (!check("open editor", shell.openPaths({top}) && view(shell))) {
        return 1;
    }
    auto *driver = shell.commands()->action(QStringLiteral("signal.trace.driver"));
    auto *load = shell.commands()->action(QStringLiteral("signal.trace.load"));
    auto *drivers = shell.commands()->action(QStringLiteral("signal.trace.driver.chain"));
    auto *loads = shell.commands()->action(QStringLiteral("signal.trace.load.chain"));
    auto *model = vedit::workspace::projectModelForShell(shell);
    if (!check("trace actions and project model", driver && load && drivers && loads && model)) {
        return 1;
    }
    const auto *projectMenu = shell.findChild<QMenu *>(QStringLiteral("menu-project"));
    check("Project menu owns the four live trace actions", projectMenu
          && projectMenu->actions().contains(driver) && projectMenu->actions().contains(load)
          && projectMenu->actions().contains(drivers) && projectMenu->actions().contains(loads));
    check("folder alone disables trace", !driver->isEnabled() && model->files().isEmpty());
    if (partial) {
        QFile fail(root.filePath(QStringLiteral("fail-trace")));
        if (!fail.open(QIODevice::WriteOnly)) {
            return 1;
        }
    }
    QElapsedTimer importClock;
    importClock.start();
    check("real filelist import", model->importFilelists({root.filePath(QStringLiteral("sources.f"))}));
    if (partial) {
        if (!check("initial compiler failure shows a queryable partial index", until([&] {
                return drivers->isEnabled() && drivers->toolTip().contains(QStringLiteral("partial signal index"))
                    && drivers->toolTip().contains(QStringLiteral("61"));
            }))) {
            return 1;
        }
        view(shell)->setCursorPosition({1, 7});
        drivers->trigger();
        check("partial trace displays actual connectivity and compiler caveat", until([&] { return tree(shell); })
              && hop(tree(shell), "top.u0.q", "top.first")
              && traceNotice(tree(shell)).contains(QStringLiteral("Signal connections may be incomplete")));
        check("partial trace does not publish a cache",
              QDir(state.path() + QStringLiteral("/signal-trace")).entryList(QDir::Files).isEmpty());
        return failures != 0;
    }
    if (stubFiles != 0) {
        std::printf("expecting %d source files\n", stubFiles + 4);
        if (!check("expand all source files", until([&] { return model->files().size() == stubFiles + 4; }))) {
            std::printf("project files=%lld\n", static_cast<long long>(model->files().size()));
            return 1;
        }
        until([&] { return driver->isEnabled() && load->isEnabled(); }, 500);
        const bool driverReady = check("large filelist enables Trace Driver", driver->isEnabled());
        const bool loadReady = check("large filelist enables Trace Load", load->isEnabled());
        if (!driverReady || !loadReady) {
            view(shell)->setCursorPosition({1, 7});
            pressShortcut(shell, Qt::Key_F7);
            pressShortcut(shell, Qt::Key_F9);
            std::printf("disabled action tooltips: driver='%s' load='%s'; trace_started=%d\n",
                        qPrintable(driver->toolTip()), qPrintable(load->toolTip()),
                        root.exists(QStringLiteral("trace-sizes")));
            return 1;
        }
    }
    if (!check("import enables trace", until([&] { return driver->isEnabled(); }))) {
        return 1;
    }
    if (!check("background import prepares an index without a trace action", until([&] {
            return shell.statusBar()->currentMessage().contains(QStringLiteral("Project signal index is ready."));
        }, 20000))) {
        std::printf("import status: %s\n", qPrintable(shell.statusBar()->currentMessage()));
        return 1;
    }
    std::printf("saved trace cold import files=%lld elapsed_ms=%lld\n",
                static_cast<long long>(model->files().size()),
                static_cast<long long>(importClock.elapsed()));
    if (uncached) {
        return verifyLargeSavedSnapshot(shell, root, driver);
    }
    if (oversize) {
        return verifyOversize(ownedShell, root, driver, load, loads);
    }
    vedit::workspace::settings::SettingsDialog preferences(shell.themes(), shell.commands(), settingsPath);
    check("Preferences loaded", preferences.panel()->flush());
    auto *keys = preferences.findChild<QTableWidget *>(QStringLiteral("settings-keys"));
    check("all four trace defaults are unique and conflict-free", [&] {
        for (auto *action : {driver, load, drivers, loads}) {
            const QString id = action->objectName().sliced(7);
            const auto sequence = action->shortcut();
            const int index = shortcutRow(keys, id);
            if (sequence.isEmpty() || shell.commands()->shortcutOwnerIds(sequence) != QStringList{id}
                || !shell.commands()->foreignShortcutOwners(sequence).isEmpty() || index < 0
                || keys->item(index, 1)->text() != sequence.toString()
                || keys->item(index, 2)->text() != sequence.toString()) {
                return false;
            }
        }
        return true;
    }());
    view(shell)->setCursorPosition({5, 19});
    auto *context = vedit::editor::EditorContextMenu::instanceFor(view(shell));
    std::unique_ptr<QMenu> menu(context ? context->buildMenu() : nullptr);
    check("editor menu leaves definition and references and adds trace", menu
          && menu->findChild<QAction *>(QStringLiteral("vedit.action.definition"))
          && menu->findChild<QAction *>(QStringLiteral("vedit.action.references"))
          && menu->findChild<QAction *>(QStringLiteral("vedit.action.signal.trace.driver")));
    check("editor menu displays all four trace shortcuts", menu && [&] {
        for (auto *action : {driver, load, drivers, loads}) {
            const auto *item = menu->findChild<QAction *>(QStringLiteral("vedit.action.") + action->objectName().sliced(7));
            if (item == nullptr || !item->text().endsWith(QLatin1Char('\t') + action->shortcut().toString())) {
                return false;
            }
        }
        return true;
    }());
    QElapsedTimer cold;
    cold.start();
    pressShortcut(shell, Qt::Key_F7);
    if (!check("F7 single driver opens across files", until([&] {
            return view(shell)->document()->url().toLocalFile() == leaf;
        }))) {
        std::printf("status: %s\n", qPrintable(shell.statusBar()->currentMessage()));
        return 1;
    }
    std::printf("observed action to jump ms=%lld\n", static_cast<long long>(cold.elapsed()));
    check("driver jumps to child port declaration", view(shell)->cursorPosition() == KTextEditor::Cursor(0, 56));
    view(shell)->setCursorPosition({0, 56});
    pressShortcut(shell, Qt::Key_F9);
    if (!check("F9 duplicate instances open direct chooser", until([&] { return tree(shell); }))) { return 1; }
    auto *directTree = tree(shell);
    check("chooser distinguishes both paths", row(directTree, QStringLiteral("top.u0.q"))
          && row(directTree, QStringLiteral("top.u1.q")));
    check("direct chooser stays one hop", directTree->columnCount() == 3
          && directTree->topLevelItem(0)->child(0)->childCount() == 0);
    capture(directTree, args.value(3));
    const int directInitialWidth = directTree->columnWidth(0);
    dragFirstColumn(directTree);
    const int directWidth = directTree->columnWidth(0);
    directTree->window()->close();
    pressShortcut(shell, Qt::Key_F9);
    if (!check("direct chooser reopens", until([&] { return tree(shell); }))) { return 1; }
    check("direct column size survives reopening", directWidth > directInitialWidth
          && tree(shell)->columnWidth(0) == directWidth);
    tree(shell)->window()->close();
    verifyDirectLifetime(shell, *model, load, top, leaf, args.value(7));
    if (auto *remaining = tree(shell)) {
        remaining->window()->close();
    }
    check("return to leaf for the load chain", shell.openPaths({leaf}));
    view(shell)->setCursorPosition({0, 41});
    pressShortcut(shell, Qt::Key_F9, Qt::ShiftModifier);
    if (!check("Shift+F9 load chain across module boundary", until([&] { return tree(shell); }))) { return 1; }
    auto *loadTree = tree(shell);
    auto *merger = hop(loadTree, "top.first", "top.merged", "assign");
    auto *sink1 = hop(loadTree, "top.merged", "top.out1", "assign");
    auto *sink2 = hop(loadTree, "top.merged", "top.out2", "assign");
    check("load chain follows the actual signal and port sequence", hop(loadTree, "top.u0.d", "top.u0.state", "AlwaysFF")
          && hop(loadTree, "top.u0.state", "top.u0.q", "assign")
          && hop(loadTree, "top.u0.q", "top.first", "Port q (Out)")
          && hop(loadTree, "top.u1.q", "top.second", "Port q (Out)")
          && !hop(loadTree, "top.u0.q", "top.second"));
    check("load chain branches at the same signal", merger && sink1 && sink2
          && sink1->parent() == merger && sink2->parent() == merger);
    capture(loadTree, args.value(5));
    const int initialWidth = loadTree->columnWidth(0);
    dragFirstColumn(loadTree);
    const int chainWidth = loadTree->columnWidth(0);
    check("chain header drag enables horizontal scrolling", chainWidth > initialWidth
          && loadTree->horizontalScrollBar()->maximum() > 0);
    loadTree->window()->close();
    check("open top again", shell.openPaths({top}));
    view(shell)->setCursorPosition({5, 10});
    pressShortcut(shell, Qt::Key_F7, Qt::ShiftModifier);
    if (!check("Shift+F7 driver chain opens", until([&] { return tree(shell); }))) { return 1; }
    auto *driverTree = tree(shell);
    auto *first = hop(driverTree, "top.first", "top.merged", "assign");
    auto *second = hop(driverTree, "top.second", "top.merged", "assign");
    auto *port = hop(driverTree, "top.u0.q", "top.first", "Port q (Out)");
    auto *assignment = hop(driverTree, "top.u0.state", "top.u0.q", "assign");
    check("driver upstream walk preserves direction and both branches", first && second && port && assignment
          && first->parent() == second->parent() && port->parent() == first && assignment->parent() == port
          && hop(driverTree, "top.a", "top.u0.d", "Port d (In)")
          && hop(driverTree, "top.b", "top.u1.d", "Port d (In)")
          && !hop(driverTree, "top.first", "top.u0.q"));
    check("chain column size survives reopening in the opposite direction", driverTree->columnWidth(0) == chainWidth);
    capture(driverTree, args.value(4));
    if (auto *target = port) {
        const auto before = vedit::workspace::jump::Registry::instance().deliveredCount();
        driverTree->setCurrentItem(target);
        QTest::keyClick(driverTree, Qt::Key_Return);
        check("keyboard activates a tree endpoint", until([&] {
            return view(shell)->document()->url().toLocalFile() == leaf;
        }));
        check("one keyboard activation delivers one jump",
              vedit::workspace::jump::Registry::instance().deliveredCount() == before + 1);
    }
    driverTree->window()->close();
    check("return to top", shell.openPaths({top}));
    view(shell)->setCursorPosition({8, 10});
    drivers->trigger();
    if (!check("cycle result opens", until([&] { return tree(shell); }))) { return 1; }
    check("cycle terminates visibly", hop(tree(shell), "top.cycle_a", "top.cycle_b", "Cycle"));
    tree(shell)->window()->close();
    view(shell)->setCursorPosition({11, 16});
    drivers->trigger();
    if (!check("inout driver tree opens", until([&] { return tree(shell); }))) { return 1; }
    const QPointer<QTreeWidget> inoutDrivers = tree(shell);
    check("inout child-to-parent driver and terminal assign are explicit", hop(inoutDrivers, "top.io0.pad", "top.bidi", "Port pad (InOut)")
          && hop(inoutDrivers, "No upstream signal identified", "top.io0.pad", "assign"));
    const QRect driverFrame = inoutDrivers->window()->frameGeometry();
    auto *document = view(shell)->document();
    const bool bufferEdited = document->insertText(document->documentEnd(), QStringLiteral("\n"));
    check("editing the source buffer keeps the trace window in place", bufferEdited && document->isModified()
          && resultStaysPut(shell, inoutDrivers, driverFrame));
    const bool saved = shell.saveActiveDocument();
    QTest::qWait(200);
    check("saving the source keeps the trace window in place", saved && !document->isModified()
          && resultStaysPut(shell, inoutDrivers, driverFrame));
    verifyStaleCursorToken(shell, top, driver);
    verifyDeferredTraceEdit(shell, root, driver);
    view(shell)->setCursorPosition({11, 16});
    loads->trigger();
    if (!check("inout load tree opens", until([&] { return tree(shell); }))) { return 1; }
    check("inout parent-to-child load is explicit", hop(tree(shell), "top.bidi", "top.io0.pad", "Port pad (InOut)")
          && hop(tree(shell), "top.io0.pad", "top.io0.readback", "assign"));
    const QPointer<QTreeWidget> inoutLoads = tree(shell);
    const QRect loadFrame = inoutLoads->window()->frameGeometry();
    QFile changed(leaf);
    const bool edited = changed.open(QIODevice::Append) && changed.write("\n") == 1;
    changed.close();
    QTest::qWait(150);
    check("external source edit keeps the trace window in place", edited
          && resultStaysPut(shell, inoutLoads, loadFrame));
    view(shell)->setCursorPosition({0, 7});
    drivers->trigger();
    check("non-signal cursor has explicit empty feedback", until([&] {
        return shell.statusBar()->currentMessage().contains(QStringLiteral("No elaborated signal"));
    }));
    const auto capped = root.filePath(QStringLiteral("cap.sv"));
    check("open cap fixture", shell.openPaths({capped}));
    view(shell)->setCursorPosition({1, 7});
    loads->trigger();
    if (!check("capped load tree opens", until([&] { return tree(shell); }))) { return 1; }
    auto *boundary = hop(tree(shell), "cap.n9", "cap.n10");
    check("load chain shows hop 10 and stops before hop 11", boundary
          && !hop(tree(shell), "cap.n10", "cap.n11")
          && traceNotice(tree(shell)).contains(QStringLiteral("Stopped at hop 10")));
    if (boundary != nullptr) {
        const int column = view(shell)->document()->line(1).indexOf(QStringLiteral("n10"));
        tree(shell)->setCurrentItem(boundary);
        QTest::keyClick(tree(shell), Qt::Key_Return);
        check("hop 10 jumps to the load peer", view(shell)->cursorPosition() == KTextEditor::Cursor(1, column));
        pressShortcut(shell, Qt::Key_F9, Qt::ShiftModifier);
        if (!check("load chain restarts from the hop 10 peer", until([&] { return tree(shell); })
                   && hop(tree(shell), "cap.n10", "cap.n11")
                   && hop(tree(shell), "cap.n19", "cap.n20")
                   && !hop(tree(shell), "cap.n20", "cap.n21"))) {
            return 1;
        }
    }
    const QPointer<QTreeWidget> cappedResults = tree(shell);
    const QRect cappedFrame = cappedResults->window()->frameGeometry();
    const auto filelist = root.filePath(QStringLiteral("sources.f"));
    check("removing a filelist keeps the trace window in place", model->removeFilelist(filelist)
          && !model->hasFilelist() && resultStaysPut(shell, cappedResults, cappedFrame));
    const bool imported = model->importFilelists({filelist}) && until([&] {
        return !model->isPending() && loads->isEnabled();
    });
    check("reimporting the filelist keeps the trace window in place", imported
          && resultStaysPut(shell, cappedResults, cappedFrame));
    shell.setProperty("vedit.diagnostics.toolchainSlang", QString());
    check("clearing the slang tool keeps the saved trace and its window available", loads->isEnabled()
          && resultStaysPut(shell, cappedResults, cappedFrame));
    shell.setProperty("vedit.diagnostics.toolchainSlang", traceSlang);
    check("restoring the slang tool keeps the trace window in place", loads->isEnabled()
          && resultStaysPut(shell, cappedResults, cappedFrame));
    capture(cappedResults, args.value(6));
    if (cappedResults) {
        cappedResults->window()->close();
    }

    const QString capSignals = view(shell)->document()->line(1);
    view(shell)->setCursorPosition({1, static_cast<int>(capSignals.indexOf(QStringLiteral("n40")))});
    pressShortcut(shell, Qt::Key_F7, Qt::ShiftModifier);
    if (!check("depth-limited driver chain opens", until([&] { return tree(shell); }))) {
        return 1;
    }
    auto *driverBoundary = hop(tree(shell), "cap.n30", "cap.n31");
    check("driver chain shows hop 10 and stops before hop 11", driverBoundary
          && !hop(tree(shell), "cap.n29", "cap.n30")
          && traceNotice(tree(shell)).contains(QStringLiteral("Stopped at hop 10")));
    if (driverBoundary != nullptr) {
        tree(shell)->setCurrentItem(driverBoundary);
        QTest::keyClick(tree(shell), Qt::Key_Return);
        check("hop 10 jumps to the driver peer", view(shell)->cursorPosition()
              == KTextEditor::Cursor(1, capSignals.indexOf(QStringLiteral("n30"))));
        pressShortcut(shell, Qt::Key_F7, Qt::ShiftModifier);
        check("driver chain restarts from the hop 10 peer", until([&] { return tree(shell); })
              && hop(tree(shell), "cap.n29", "cap.n30")
              && hop(tree(shell), "cap.n20", "cap.n21")
              && !hop(tree(shell), "cap.n19", "cap.n20"));
    }
    if (auto *remaining = tree(shell)) {
        remaining->window()->close();
    }
    verifyWidthBoundary(shell, root, args);
    verifyOmittedWidthNotice(shell);
    if (auto *remaining = tree(shell)) {
        remaining->window()->close();
    }
    verifySameLocationAndTerminalJump(shell, root);
    if (auto *remaining = tree(shell)) {
        remaining->window()->close();
    }
    check("return to the cap fixture for rebinding", shell.openPaths({capped}));
    view(shell)->setCursorPosition({1, 7});

    const QString id = QStringLiteral("signal.trace.load.chain");
    const QKeySequence custom(Qt::CTRL | Qt::SHIFT | Qt::Key_F9);
    auto *keyEditor = preferences.findChild<QKeySequenceEdit *>(QStringLiteral("settings-shortcut-editor"));
    auto *assign = preferences.findChild<QPushButton *>(QStringLiteral("settings-assign"));
    const int bindingRow = shortcutRow(keys, id);
    if (!check("Preferences exposes the trace rebind controls", keyEditor && assign && bindingRow >= 0)) {
        return 1;
    }
    preferences.show();
    keys->selectRow(bindingRow);
    keyEditor->setKeySequence(custom);
    assign->click();
    check("rebind immediately updates the live QAction", loads->shortcut() == custom);
    preferences.accept();
    const bool flushed = preferences.panel()->flush();
    vedit::app::JsonShortcutStore persisted(state.filePath(QStringLiteral("shortcuts.json")));
    QString loadError;
    persisted.load(&loadError);
    check("trace rebind persisted", flushed && loadError.isEmpty() && persisted.shortcut(id, {}) == custom);
    const auto traceReady = [&] {
        return !model->isPending() && loads->isEnabled() && loads->shortcut() == custom;
    };
    check("load chain is ready after Preferences refresh", until(traceReady));
    QSignalSpy traceTriggered(loads, &QAction::triggered);
    pressShortcut(shell, Qt::Key_F9, Qt::ShiftModifier);
    QTest::qWait(120);
    check("rebind removes the old key", traceTriggered.isEmpty() && tree(shell) == nullptr);
    until(traceReady);
    pressShortcut(shell, Qt::Key_F9, Qt::ControlModifier | Qt::ShiftModifier);
    if (!check("new shortcut triggers the same chain in the live editor", until([&] { return tree(shell); })
               && traceTriggered.size() == 1)) {
        std::printf("rebind triggers=%lld enabled=%d effective=%s shell-active=%d status=%s\n",
                    static_cast<long long>(traceTriggered.size()), loads->isEnabled(),
                    qPrintable(loads->shortcut().toString()), shell.isActiveWindow(),
                    qPrintable(shell.statusBar()->currentMessage()));
    }
    verifyFilelistRefresh(shell, root, *model);
    QTemporaryDir otherProject;
    QPointer<QWidget> oldResults = tree(shell) ? tree(shell)->window() : nullptr;
    const bool hadResults = oldResults && oldResults->isVisible();
    shell.setProjectRoot(otherProject.path());
    check("switching projects dismisses the displayed chooser", hadResults
          && (!oldResults || !oldResults->isVisible()) && shell.projectRoot() == otherProject.path()
          && !tree(shell));
    shell.setProjectRoot(project.path());
    if (check("original project is ready for a new query", until(traceReady))) {
        loads->trigger();
        shell.setProjectRoot(otherProject.path());
        QTest::qWait(350);
        check("a pending trace cannot reopen a chooser in another project", !tree(shell));
    }
    std::printf("failures=%d\n", failures);
    return failures != 0;
}
