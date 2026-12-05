#include "app_shell.h"
#include "command_registry.h"
#include "editor_area.h"
#include "../../editor/kernel/ktexteditor_provider.h"
#include "../../editor/kernel/undo_ops.h"
#include "panel_registry.h"
#include "plugins/plugin_services.h"
#include "runtime_init.h"
#include "session_store.h"

#include <KTextEditor/Document>
#include <KTextEditor/View>
#include <QAction>
#include <QApplication>
#include <QDockWidget>
#include <QFile>
#include <QJsonArray>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTest>
#include <QTreeWidget>

#include <algorithm>
#include <functional>
#include <memory>
#include <optional>

namespace {

using vedit::plugins::PluginServices;
constexpr auto kSeat = "sample";
constexpr auto kOther = "other";

struct Reply {
    QJsonValue result = QJsonValue::Undefined;
    int error = 0;
};

struct Event {
    QString method;
    QJsonObject params;
};

Reply call(PluginServices &services, const QString &seat, const QString &method, const QJsonObject &params = {})
{
    Reply result;
    services.dispatch(seat, method, params, [&](const QJsonValue &value) { result.result = value; },
                      [&](int code, const QString &text) {
        qInfo().noquote() << method << code << text;
        result.error = code;
    });
    return result;
}

QJsonObject range(int start, int end)
{
    return {{"start", QJsonObject{{"line", 0}, {"column", start}}},
            {"end", QJsonObject{{"line", 0}, {"column", end}}}};
}

bool hasEvent(const QList<Event> &events, const QString &method, const QJsonObject &params)
{
    return std::any_of(events.cbegin(), events.cend(), [&](const Event &event) {
        return event.method == method && event.params == params;
    });
}

bool waitFor(const std::function<bool()> &predicate)
{
    return QTest::qWaitFor(predicate, 5000);
}

bool writeFile(const QString &path, const QByteArray &content)
{
    QFile stream(path);
    return stream.open(QIODevice::WriteOnly) && stream.write(content) == content.size();
}

QByteArray readFile(const QString &path)
{
    QFile stream(path);
    return stream.open(QIODevice::ReadOnly) ? stream.readAll() : QByteArray();
}

#define CHECK(expression) \
    do { \
        if (!(expression)) { \
            qCritical().noquote() << "FAIL line" << __LINE__ << #expression; \
            return 1; \
        } \
    } while (false)

} // namespace

int main(int argc, char **argv)
{
    vedit_runtime_init();
    QApplication application(argc, argv);
    const QTemporaryDir fixture;
    CHECK(fixture.isValid());
    const QString path = fixture.filePath("first.sv");
    const QString otherPath = fixture.filePath("other.sv");
    const QString initial = QStringLiteral("A\U0001f600B\nline\n");
    CHECK(writeFile(path, initial.toUtf8()));
    CHECK(writeFile(otherPath, "other\n"));

    vedit::app::ShellOptions options;
    options.stateDir = fixture.filePath("state");
    options.showDefaultPanels = false;
    options.restoreSession = false;
    vedit::app::ApplicationShell shell(options);
    shell.setEditorProvider(std::make_unique<vedit::editor::EditCoreProvider>());
    shell.resize(1120, 800);
    shell.show();
    application.processEvents();

    QList<Event> events;
    PluginServices services(shell);
    services.attach(kSeat, fixture.path(), [&](const QString &method, const QJsonObject &params) {
        events.append({method, params});
    });
    services.attach(kOther, fixture.path(), [](const QString &, const QJsonObject &) {});
    CHECK(call(services, kSeat, "editor.context").result == QJsonObject({{"projectRoot", QJsonValue::Null}, {"activePath", QJsonValue::Null}}));
    const QJsonObject registration{{"id", "show"}, {"title", "Plugin Demo"}};
    CHECK(call(services, kSeat, "command.register", registration).result.isNull());
    CHECK(call(services, kSeat, "command.register", registration).error == -32002);
    CHECK(call(services, kOther, "command.register", registration).result.isNull());
    CHECK(!shell.commands()->action("plugin.sample.show"));
    CHECK(!shell.commands()->action("plugin.other.show"));

    const QJsonObject button{{"id", "run"}, {"type", "button"}, {"text", "Run"}};
    const QJsonObject input{{"id", "input"}, {"type", "input"}, {"text", "initial"}};
    const QJsonObject child{{"id", "child"}, {"cells", QJsonArray{"Child", "ready"}}};
    const QJsonObject parent{{"id", "root"}, {"cells", QJsonArray{"Parent", "expanded"}}, {"children", QJsonArray{child}}};
    const QJsonObject tree{{"id", "tree"}, {"type", "tree"}, {"columns", QJsonArray{"Node", "State"}}, {"rows", QJsonArray{parent}}};
    const QJsonObject table{{"id", "table"}, {"type", "table"}, {"columns", QJsonArray{"Name", "State"}}, {"rows", QJsonArray{child}}};
    const QJsonObject label{{"id", "status"}, {"type", "label"}, {"text", "<b>literal</b>"}};
    CHECK(call(services, kSeat, "dock.create", {{"id", "demo"}, {"title", "Plugin Demo"}, {"controls", QJsonArray{button, input, tree, table, label}}}).result.isNull());
    CHECK(call(services, kSeat, "dock.show", {{"id", "demo"}}).error == -32004);
    CHECK(!shell.panels()->contains("plugin.sample.demo"));
    services.activate(kSeat);
    application.processEvents();
    CHECK(events.isEmpty());
    CHECK(call(services, kOther, "dock.show", {{"id", "demo"}}).error == -32004);
    const QString filelistPath = fixture.filePath("files.f");
    CHECK(writeFile(filelistPath, "first.sv\n"));
    std::optional<vedit::app::FileOpenMode> openMode;
    auto openConnection = QObject::connect(&shell, &vedit::app::ApplicationShell::fileOpened, &shell,
        [&](const QString &openedPath, vedit::app::FileOpenMode mode) {
            if (openedPath == filelistPath) {
                openMode = mode;
            }
        });
    CHECK(call(services, kSeat, "editor.open", {{"path", filelistPath}}).result.isNull());
    CHECK(openMode == vedit::app::FileOpenMode::OpenOnly && shell.projectRoot().isEmpty());
    QObject::disconnect(openConnection);
    CHECK(waitFor([&] { return hasEvent(events, "editor.activeChanged", {{"path", filelistPath}}); }));
    CHECK(!hasEvent(events, "editor.projectChanged", {{"projectRoot", QJsonValue::Null}}));
    CHECK(call(services, kSeat, "dock.show", {{"id", "demo"}}).result.isNull());
    application.processEvents();
    auto *dock = shell.panels()->dock("plugin.sample.demo");
    CHECK(dock && dock->isVisible());
    auto *command = shell.commands()->action("plugin.sample.show");
    QMenu *projectMenu = nullptr;
    for (auto *menu : shell.findChildren<QMenu *>("menu-project")) {
        if (menu->actions().contains(command)) {
            projectMenu = menu;
            break;
        }
    }
    CHECK(projectMenu);
    command->trigger();
    CHECK(waitFor([&] { return hasEvent(events, "command.invoked", {{"id", "show"}}); }));
    auto *run = dock->findChild<QPushButton *>("plugin-control-run");
    auto *line = dock->findChild<QLineEdit *>("plugin-control-input");
    auto *hierarchy = dock->findChild<QTreeWidget *>("plugin-control-tree");
    auto *grid = dock->findChild<QTableWidget *>("plugin-control-table");
    CHECK(run && line && hierarchy && grid);
    QTest::mouseClick(run, Qt::LeftButton);
    line->selectAll();
    QTest::keyClicks(line, "new value");
    QTest::keyClick(line, Qt::Key_Return);
    const auto *root = hierarchy->topLevelItem(0);
    hierarchy->expandAll();
    application.processEvents();
    CHECK(root && root->childCount() == 1);
    QTest::mouseClick(hierarchy->viewport(), Qt::LeftButton, Qt::NoModifier, hierarchy->visualItemRect(root->child(0)).center());
    QTest::mouseClick(grid->viewport(), Qt::LeftButton, Qt::NoModifier, grid->visualItemRect(grid->item(0, 1)).center());
    CHECK(waitFor([&] { return hasEvent(events, "dock.activated", {{"dockId", "demo"}, {"controlId", "table"}, {"value", "child"}}); }));
    CHECK(hasEvent(events, "dock.activated", {{"dockId", "demo"}, {"controlId", "tree"}, {"value", "child"}}));
    CHECK(hasEvent(events, "dock.activated", {{"dockId", "demo"}, {"controlId", "run"}, {"value", QJsonValue::Null}}));
    CHECK(hasEvent(events, "dock.activated", {{"dockId", "demo"}, {"controlId", "input"}, {"value", "new value"}}));
    services.activate(kOther);
    services.sendInitialContext();
    CHECK(waitFor([&] { return hasEvent(events, "editor.projectChanged", {{"projectRoot", QJsonValue::Null}}); }));
    CHECK(call(services, kOther, "dock.show", {{"id", "demo"}}).error == -32003);
    if (application.arguments().size() > 1) {
        CHECK(shell.grab().save(application.arguments().at(1)));
    }
    CHECK(call(services, kSeat, "dock.update", {{"id", "demo"}, {"controls", QJsonArray{button, button}}}).error == -32602);
    CHECK(dock->findChild<QTreeWidget *>("plugin-control-tree") == hierarchy);
    CHECK(call(services, kSeat, "dock.update", {{"id", "demo"}, {"controls", QJsonArray{button}}}).result.isNull());
    CHECK(!dock->findChild<QTreeWidget *>("plugin-control-tree"));
    dock->close();
    CHECK(!dock->isVisible());
    CHECK(call(services, kSeat, "dock.show", {{"id", "demo"}}).result.isNull());
    CHECK(dock->isVisible());
    qInfo("PASS Qt command and dock controls");

    CHECK(call(services, kSeat, "editor.open", {{"path", path}, {"position", QJsonObject{{"line", 0}, {"column", 3}}}}).result.isNull());
    auto *pane = shell.editorArea()->activePane();
    auto *view = vedit::editor::viewFor(pane->editorWidget());
    CHECK(view && view->cursorPosition() == KTextEditor::Cursor(0, 3));
    CHECK(call(services, kSeat, "editor.getText", {{"path", path}}).result.toObject().value("text") == initial);
    CHECK(call(services, kSeat, "editor.getText", {{"path", path}, {"range", range(1, 2)}}).error == -32602);
    CHECK(call(services, kSeat, "editor.getText", {{"path", otherPath}}).error == -32001);
    CHECK(call(services, kSeat, "editor.replaceText", {{"path", path}, {"range", range(0, 1)}, {"text", "Z"}, {"expectedText", "wrong"}}).error == -32002);
    view->setSelection(KTextEditor::Range(0, 0, 0, 1));
    CHECK(call(services, kSeat, "editor.getSelection", {{"path", path}}).result.toObject() == QJsonObject({{"text", "A"}, {"range", range(0, 1)}}));
    CHECK(call(services, kSeat, "editor.replaceSelection", {{"path", path}, {"text", "Z"}, {"expectedText", "A"}, {"expectedRange", range(0, 3)}}).error == -32002);
    CHECK(call(services, kSeat, "editor.replaceSelection", {{"path", path}, {"text", "Z"}, {"expectedText", "A"}, {"expectedRange", range(0, 1)}}).result.isNull());
    CHECK(pane->isActiveTabModified());
    CHECK(readFile(path) == initial.toUtf8());
    CHECK(vedit::editor::documentUndo(view->document()));
    CHECK(view->document()->text() == initial);
    CHECK(call(services, kSeat, "editor.replaceText", {{"path", path}, {"range", range(0, 1)}, {"text", "Z"}, {"expectedText", "A"}}).result.isNull());
    CHECK(shell.saveActiveDocument());
    CHECK(readFile(path).startsWith("Z"));
    CHECK(waitFor([&] { return hasEvent(events, "editor.saved", {{"path", path}}); }));
    CHECK(hasEvent(events, "editor.activeChanged", {{"path", path}}));
    shell.setProjectRoot(fixture.path());
    CHECK(waitFor([&] { return hasEvent(events, "editor.projectChanged", {{"projectRoot", fixture.path()}}); }));
    qInfo("PASS real KTextEditor navigation, UTF-16, dirty buffer, undo, and save events");

    const auto tool = call(services, kSeat, "tool.run", {{"program", "/bin/sh"}, {"args", QJsonArray{"-c", "printf out; printf err >&2; exit 7"}}});
    const QString id = tool.result.toObject().value("id").toString();
    CHECK(!id.isEmpty());
    CHECK(waitFor([&] { return hasEvent(events, "tool.exited", {{"id", id}, {"exitCode", 7}, {"status", "exited"}}); }));
    CHECK(hasEvent(events, "tool.output", {{"id", id}, {"stream", "stdout"}, {"text", "out"}}));
    CHECK(hasEvent(events, "tool.output", {{"id", id}, {"stream", "stderr"}, {"text", "err"}}));
    const QJsonObject sleep{{"program", "/bin/sleep"}, {"args", QJsonArray{"10"}}};
    const auto slow = call(services, kSeat, "tool.run", sleep).result.toObject();
    const QString slowId = slow.value("id").toString();
    CHECK(!slowId.isEmpty());
    CHECK(call(services, kSeat, "tool.run", sleep).error == -32002);
    CHECK(call(services, kOther, "tool.stop", {{"id", slowId}}).error == -32003);
    CHECK(call(services, kSeat, "tool.stop", {{"id", slowId}}).result.isNull());
    CHECK(waitFor([&] { return hasEvent(events, "tool.exited", {{"id", slowId}, {"exitCode", QJsonValue::Null}, {"status", "cancelled"}}); }));
    qInfo("PASS asynchronous tool streams, exit status, cancellation, and ownership");

    shell.addDockWidget(Qt::LeftDockWidgetArea, dock);
    dock->hide();
    CHECK(shell.saveSession());
    options.restoreSession = true;
    {
        vedit::app::ApplicationShell restarted(options);
        restarted.show();
        CHECK(!restarted.panels()->contains("plugin.sample.demo"));
        PluginServices restored(restarted);
        restored.attach(kSeat, fixture.path(), [](const QString &, const QJsonObject &) {});
        CHECK(call(restored, kSeat, "dock.create", {{"id", "demo"}, {"title", "Plugin Demo"}, {"controls", QJsonArray{button}}}).result.isNull());
        restored.activate(kSeat);
        application.processEvents();
        auto *savedDock = restarted.panels()->dock("plugin.sample.demo");
        CHECK(savedDock && restarted.dockWidgetArea(savedDock) == Qt::LeftDockWidgetArea);
        CHECK(savedDock->isHidden());
        CHECK(call(restored, kSeat, "dock.show", {{"id", "demo"}}).result.isNull());
        CHECK(savedDock->isVisible());
    }
    {
        vedit::app::ApplicationShell absent(options);
        CHECK(!absent.panels()->dock("plugin.sample.demo"));
        const auto diagnostics = absent.diagnostics();
        CHECK(std::none_of(diagnostics.cbegin(), diagnostics.cend(), [](const QString &message) {
            return message.contains(QStringLiteral("plugin.sample.demo"));
        }));
        CHECK(absent.saveSession());
        CHECK(!absent.sessionStore()->loadState(nullptr).panels.contains("plugin.sample.demo"));
    }
    qInfo("PASS asynchronous dock restore and absent plugin restart");

    services.detach(kSeat);
    CHECK(!shell.commands()->action("plugin.sample.show"));
    CHECK(shell.commands()->action("plugin.other.show"));
    CHECK(!shell.panels()->contains("plugin.sample.demo"));
    CHECK(!shell.commands()->action("view.panel.plugin.sample.demo"));
    qInfo("PASS service detach cleanup");
    return 0;
}
