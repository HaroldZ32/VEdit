#include "app_shell.h"
#include "command_registry.h"
#include "diagnostics_controller.h"
#include "diagnostics_integration.h"
#include "diagnostics_panel.h"
#include "editor_area.h"
#include "editor_provider.h"
#include "ktexteditor_provider.h"
#include "module_tree_integration.h"
#include "module_tree_panel.h"
#include "panel_registry.h"
#include "project_integration.h"
#include "project_model.h"
#include "project_macro_override_fixture.h"
#include "project_realtime_context.h"
#include "runtime_init.h"
#include "toolchain.h"

#include <KTextEditor/Document>
#include <KTextEditor/View>
#include <QAction>
#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QInputDialog>
#include <QKeyEvent>
#include <QListWidget>
#include <QPushButton>
#include <QTemporaryDir>
#include <QThread>
#include <QTimer>
#include <QTreeView>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>

#include <algorithm>
#include <cstdio>

namespace {
using namespace Qt::StringLiterals;
namespace workspace = vedit::workspace;
namespace diagnostics = workspace::diagnostics;

bool writeFile(const QString &path, const QByteArray &content)
{
    QFile file(path);
    return QDir().mkpath(QFileInfo(path).absolutePath()) && file.open(QIODevice::WriteOnly)
        && file.write(content) == content.size();
}

bool waitFor(auto predicate, int timeoutMs = 7000)
{
    QElapsedTimer elapsed;
    elapsed.start();
    do {
        QApplication::processEvents();
        if (predicate()) {
            return true;
        }
        QThread::msleep(10);
    } while (elapsed.elapsed() < timeoutMs);
    return false;
}

bool addDefine(QWidget &shell, const QString &define)
{
    auto *button = shell.findChild<QPushButton *>(u"project-add-define"_s);
    if (button == nullptr) {
        return false;
    }
    bool submitted = false;
    QTimer::singleShot(0, &shell, [&] {
        auto *dialog = qobject_cast<QInputDialog *>(QApplication::activeModalWidget());
        if (dialog != nullptr) {
            dialog->setTextValue(define);
            dialog->accept();
            submitted = true;
        }
    });
    button->click();
    return submitted;
}

bool removeDefine(QWidget &shell, const QString &define)
{
    auto *list = shell.findChild<QListWidget *>(u"project-defines"_s);
    auto *button = shell.findChild<QPushButton *>(u"project-remove-define"_s);
    if (list == nullptr || button == nullptr) {
        return false;
    }
    const auto items = list->findItems(define, Qt::MatchExactly);
    if (items.size() != 1) {
        return false;
    }
    list->setCurrentItem(items.constFirst());
    button->click();
    return true;
}
int dirtyBufferAfterCatalogFailure()
{
    QTemporaryDir temp;
    const QString root = temp.filePath(u"project"_s);
    const QString state = temp.filePath(u"state"_s);
    const QString source = root + u"/top.sv"_s;
    const QString missing = root + u"/generated_but_absent.sv"_s;
    const QString filelist = root + u"/top.f"_s;
    const QByteArray saved = "`include \"t75_header.svh\"\nmodule t75_top;\n"
                             "wire [`T75_WIDTH-1:0] payload;\nassign payload = `T75_CONST;\nendmodule\n";
    if (!temp.isValid() || !writeFile(source, saved)
        || !writeFile(filelist, "+incdir+inc\n+define+T75_WIDTH=8\ntop.sv\ngenerated_but_absent.sv\n")
        || !writeFile(root + u"/inc/t75_header.svh"_s, "`define T75_CONST 1\n")
        || !writeFile(state + u"/settings.toml"_s,
                      "\"tools.lsp_backend\" = \"slang\"\n\"tools.lint_engine\" = \"slang\"\n")) {
        return 1;
    }

    auto editor = vedit::editor::makeEditCoreProvider();
    vedit::app::ShellOptions options;
    options.projectRoot = root;
    options.stateDir = state;
    options.restoreSession = false;
    options.showDefaultPanels = false;
    vedit::app::ApplicationShell shell(options);
    shell.editorArea()->setProvider(editor.get());
    auto *pane = shell.editorArea()->ensurePane();
    workspace::IntegrationOptions integration;
    integration.projectRoot = root;
    integration.stateDir = state;
    workspace::installProject(shell, integration);
    workspace::installDiagnostics(shell, integration);
    shell.panels()->showPanel(u"outline"_s, &shell);
    auto *panel = shell.findChild<diagnostics::DiagnosticsPanel *>();
    auto *model = workspace::projectModelForShell(shell);
    auto *controller = workspace::diagnosticsControllerForShell(shell);
    shell.show();
    QString error;
    if (panel == nullptr || model == nullptr || controller == nullptr
        || !model->importFilelists({filelist}, &error) || !pane->openFile(source, &error)
        || !waitFor([&] { return !model->isPending() && model->files().contains(missing); })) {
        std::printf("CATALOG-FALLBACK setup failed: %s\n", qPrintable(error));
        return 1;
    }
    const auto waiting = [&] {
        return !controller->documentAnalysisAvailable()
            && controller->documentAnalysisReason().contains(u"Waiting for the project module catalog");
    };
    const bool pending = waitFor(waiting);
    const auto revision = shell.property("vedit.project.filesRevision");
    shell.setProperty("vedit.moduleTree.failedCatalogFilesRevision", revision.toULongLong() + 1);
    QElapsedTimer staleWindow;
    staleWindow.start();
    const bool staleIgnored = waitFor([&] { return staleWindow.elapsed() >= 700 && waiting(); })
        && !controller->documentAnalysisCurrentFileOnly();

    // The real catalog process sees a missing declared file and produces no AST.
    workspace::installModuleTree(shell, integration);
    const bool limited = waitFor([&] {
        return shell.property("vedit.moduleTree.failedCatalogFilesRevision") == revision
            && controller->documentAnalysisCurrentFileOnly() && controller->documentAnalysisAvailable()
            && controller->inspectSlangBuildFor(source).value(u"state"_s).toString() == u"acknowledged";
    }, 15000);
    const auto acknowledged = controller->inspectSlangBuildFor(source).value(u"text"_s).toString();
    const bool reliableInputs = acknowledged.contains(u"T75_WIDTH=8")
        && acknowledged.contains(u"/inc\"") && acknowledged.contains(u"/top.sv\"")
        && !acknowledged.contains(u"generated_but_absent");
    auto *view = qobject_cast<KTextEditor::View *>(pane->editorWidget());
    if (view == nullptr || view->document() == nullptr) {
        return 1;
    }
    const auto errors = [&] {
        QStringList result;
        for (const auto &row : controller->lowerRowsForFile(source)) {
            if (row.severity == 1) {
                result.append(row.message);
            }
        }
        return result.join(u'|');
    };
    const auto dirtyStatus = [&] {
        return panel->statusText().contains(u"editor buffer, not saved yet")
            && panel->statusText().contains(u"only the current file");
    };
    auto dirty = QString::fromUtf8(saved);
    dirty.replace(u"endmodule"_s, u"t75_real_unknown u_bad ();\nendmodule"_s);
    view->document()->setText(dirty);
    const bool editsChecked = waitFor([&] {
        const QString rows = errors();
        return dirtyStatus() && panel->errorCount() == 1 && rows.contains(u"unknown module 't75_real_unknown'")
            && !rows.contains(u"T75_WIDTH") && !rows.contains(u"T75_CONST");
    }, 15000);
    const auto beforeRepair = controller->analysisCount();
    view->document()->setText(QString::fromUtf8(saved) + u"// repaired in the buffer\n"_s);
    const bool cleared = waitFor([&] {
        const auto status = controller->statusForFile(source);
        return controller->analysisCount() > beforeRepair && dirtyStatus() && panel->errorCount() == 0
            && (status == diagnostics::DiagnosticsController::FileStatus::Clean
                || status == diagnostics::DiagnosticsController::FileStatus::Warning);
    }, 12000);
    QFile disk(source);
    const bool unsaved = disk.open(QIODevice::ReadOnly) && disk.readAll() == saved
        && view->document()->isModified();
    const bool automatic = controller->projectPassSerial() == 0;

    // Once a successful catalog is published the same editor returns to the full project route.
    auto *holder = shell.findChild<QObject *>(u"module-tree-holder"_s);
    const bool refreshed = holder != nullptr && writeFile(missing, "module generated_ok; endmodule\n")
        && QMetaObject::invokeMethod(holder, "refreshNow") && waitFor([&] {
            return shell.property("vedit.moduleTree.catalogFilesRevision") == revision
                && !shell.property("vedit.moduleTree.failedCatalogFilesRevision").isValid()
                && !controller->documentAnalysisCurrentFileOnly()
                && controller->inspectSlangBuildFor(source).value(u"state"_s).toString() == u"acknowledged";
        }, 15000);
    std::printf("CATALOG-FALLBACK pending=%d stale_ignored=%d limited=%d flags=%d dirty_error=%d "
                "cleared=%d unsaved=%d automatic=%d recovered=%d\n",
                pending, staleIgnored, limited, reliableInputs, editsChecked, cleared, unsaved,
                automatic, refreshed);
    return pending && staleIgnored && limited && reliableInputs && editsChecked && cleared
        && unsaved && automatic && refreshed ? 0 : 1;
}

int importedReparseFallback()
{
    QTemporaryDir temp;
    const QString root = temp.filePath(u"project"_s);
    const QString state = temp.filePath(u"state"_s);
    const QString filelist = root + u"/sources.f"_s;
    const QString macros = root + u"/rtl/defines.sv"_s;
    const QString source = root + u"/rtl/lower.sv"_s;
    const QString server = temp.filePath(u"verible-verilog-ls"_s);
    const QByteArray saved = "module lower;\n"
                             "  logic [`ORDERED_WIDTH-1:0] payload;\n"
                             "  logic broken_syntax\n"
                             "endmodule\n";
    if (!temp.isValid() || !writeFile(filelist, "-F rtl/compilation.f\n")
        || !writeFile(root + u"/rtl/compilation.f"_s, "defines.sv\nlower.sv\n")
        || !writeFile(macros, "`define ORDERED_WIDTH 8\n") || !writeFile(source, saved)
        || !writeFile(server, "#!/bin/sh\nexit 1\n")
        || !QFile::setPermissions(server, QFileDevice::ReadOwner | QFileDevice::WriteOwner
                                  | QFileDevice::ExeOwner)
        || !writeFile(state + u"/settings.toml"_s,
                      "\"tools.lsp_backend\" = \"verible\"\n\"tools.lint_engine\" = \"slang\"\n"
                      "\"tools.verible_ls\" = \"" + server.toUtf8() + "\"\n")) {
        std::puts("REPARSE fixture creation failed");
        return 1;
    }

    auto editor = vedit::editor::makeEditCoreProvider();
    vedit::app::ShellOptions options;
    options.projectRoot = root;
    options.stateDir = state;
    options.restoreSession = false;
    vedit::app::ApplicationShell shell(options);
    shell.editorArea()->setProvider(editor.get());
    auto *pane = shell.editorArea()->ensurePane();
    workspace::IntegrationOptions integration;
    integration.projectRoot = root;
    integration.stateDir = state;
    workspace::installProject(shell, integration);
    workspace::installDiagnostics(shell, integration);
    auto *model = workspace::projectModelForShell(shell);
    auto *controller = workspace::diagnosticsControllerForShell(shell);
    auto *reparse = shell.commands()->action(u"project.reparse"_s);
    shell.show();
    QString error;
    if (model == nullptr || controller == nullptr || reparse == nullptr
        || !model->importFilelists({filelist}, &error) || !pane->openFile(macros, &error)
        || !pane->openFile(source, &error) || !waitFor([&] {
            return !model->isPending() && model->files() == QStringList{macros, source}
                && controller->projectFiles() == model->files()
                && controller->analyzeFileName() == source
                && controller->session().state == diagnostics::BackendState::Failed;
        })) {
        std::printf("REPARSE setup failed %s\n", qPrintable(error));
        return 1;
    }
    const auto fallbackRows = [&] {
        QStringList rows;
        for (const auto &row : controller->lowerRowsForFile(source)) {
            if (row.source == u"slang") {
                rows.append(row.message);
            }
        }
        return rows.join(u'|');
    };
    const auto completed = [&] {
        const auto report = controller->fileSetReport();
        return report.slangRequested > 0 && report.slangCompleted == report.slangRequested;
    };
    reparse->trigger();
    const bool settled = waitFor(completed);
    const QString cleanRows = fallbackRows();
    const int builds = controller->fileSetReport().slangRequested;
    const bool context = settled && builds == 1 && cleanRows.contains(u"expected ';'")
        && !cleanRows.contains(u"unknown macro");
    std::printf("REPARSE saved context=%d builds=%d rows=[%s]\n", context, builds, qPrintable(cleanRows));

    auto *view = qobject_cast<KTextEditor::View *>(pane->editorWidget());
    if (view == nullptr) {
        return 1;
    }
    view->document()->setText(u"module lower; endmodule\n"_s);
    reparse->trigger();
    const bool dirtySettled = waitFor([&] {
        const auto report = controller->fileSetReport();
        return report.slangCompleted == report.slangRequested
            && controller->session().state == diagnostics::BackendState::Failed;
    });
    const bool dirtyClean = dirtySettled && fallbackRows().isEmpty();
    std::printf("REPARSE unsaved disk-rows-hidden=%d rows=[%s]\n", dirtyClean, qPrintable(fallbackRows()));
    return context && dirtyClean ? 0 : 1;
}

enum class OrderedOwnerFixture { LiteralInclude, ManyProviders, ComputedInclude };

int independentCatalogChildren(bool mixed = false, bool savedMixed = false, bool stableSibling = false,
                               OrderedOwnerFixture fixture = OrderedOwnerFixture::LiteralInclude)
{
    QTemporaryDir temp;
    const QString root = temp.filePath(u"project"_s);
    const QString filelist = root + u"/top.f"_s;
    const QString parent = root + u"/rtl/parent.sv"_s;
    const QString left = root + u"/rtl/left.sv"_s;
    const QString right = root + u"/rtl/right.sv"_s;
    const QString provider = root + u"/rtl/provider.sv"_s;
    const QString orderedOwner = root + u"/rtl/nonmatching_filename.sv"_s;
    const QString maskedOwner = root + u"/rtl/masked_owner.sv"_s;
    QStringList expectedFiles{provider};
    QByteArray outer = "../rtl/provider.sv\n";
    if (fixture == OrderedOwnerFixture::ManyProviders) {
        for (int index = 1; index <= 64; ++index) {
            const QByteArray file = "provider_" + QByteArray::number(index) + ".sv";
            const QString path = root + u"/rtl/"_s + QString::fromUtf8(file);
            if (!writeFile(path, "`undef ENABLE_ORDERED_OWNER\n`define ENABLE_ORDERED_OWNER "
                                    + QByteArray::number(index) + '\n')) {
                return 1;
            }
            outer += "../rtl/" + file + '\n';
            expectedFiles.append(path);
        }
    }
    outer += "../rtl/parent.sv\n-f nested/guarded.f\n";
    expectedFiles.append({parent, left, right});
    if (mixed) {
        expectedFiles.append({orderedOwner, maskedOwner});
    }
    QByteArray nested = "../../rtl/left.sv\n../../rtl/right.sv\n";
    if (mixed) {
        nested += "../../rtl/nonmatching_filename.sv\n../../rtl/masked_owner.sv\n";
    }
    nested += "+incdir+../../include\n+define+USE_CONFIGURED_PORT\n";
    QByteArray mixedUses = "  extra_one u_extra_one (.bad_extra_one(1'b0));\n"
                           "  extra_two u_extra_two (.bad_extra_two(1'b0));\n"
                           "  masked_child u_masked();\n"
                           "  unimported_decoy u_absent();\n";
    if (stableSibling) {
        mixedUses += "  stable_sibling u_sibling (.bad_sibling(1'b0));\n";
    }
    QByteArray saved = "module parent;\n"
                       "  guarded_left u_left (.configured_port(1'b0));\n"
                       "  guarded_right u_right (.configured_port(1'b0));\n";
    if (savedMixed) {
        saved += mixedUses;
    }
    saved += "endmodule\n";
    QByteArray providerText = "`define FILE_LOCAL_GUARD\n`define ENABLE_ORDERED_OWNER\n";
    QByteArray orderedText = "`ifdef ENABLE_ORDERED_OWNER\n`include \"extra_modules.svh\"\n`endif\n";
    QByteArray headerText = "module extra_one(input bit data); endmodule\n"
                            "module extra_two(input bit data); endmodule\n";
    if (fixture == OrderedOwnerFixture::ComputedInclude) {
        providerText += "`define EXTRA_HEADER(name) `\"name.svh`\"\n`define HEADER_VISIBLE\n";
        orderedText = "`ifdef ENABLE_ORDERED_OWNER\n`include `EXTRA_HEADER(extra_modules)\n`endif\n";
        headerText = "`ifdef HEADER_VISIBLE\n" + headerText + "`endif\n";
    }
    if (stableSibling) {
        orderedText += "module stable_sibling(input bit data); endmodule\n";
    }
    if (!temp.isValid() || !writeFile(filelist, "-f lists/children.f\n")
        || !writeFile(root + u"/lists/children.f"_s, outer)
        || !writeFile(root + u"/lists/nested/guarded.f"_s, nested)
        || !writeFile(root + u"/include/ports.svh"_s,
                      "`ifdef USE_CONFIGURED_PORT\n`define PORT_NAME configured_port\n"
                      "`else\n`define PORT_NAME alternate_port\n`endif\n")
        || !writeFile(provider, providerText)
        || (mixed && (!writeFile(orderedOwner, orderedText)
                      || !writeFile(root + u"/include/extra_modules.svh"_s, headerText)
                      || !writeFile(maskedOwner, "`ifndef USE_CONFIGURED_PORT\n"
                                                 "module masked_child; endmodule\nmodule extra_one; endmodule\n"
                                                 "module extra_two; endmodule\n`endif\n")
                      || !writeFile(root + u"/rtl/unimported.sv"_s,
                                    "module unimported_decoy; endmodule\n")))
        || !writeFile(parent, saved)
        || !writeFile(left, "`ifndef FILE_LOCAL_GUARD\n`include \"ports.svh\"\n"
                            "module guarded_left(input bit `PORT_NAME); endmodule\n`endif\n")
        || !writeFile(right, "`ifndef FILE_LOCAL_GUARD\n`include \"ports.svh\"\n"
                             "module guarded_right(input bit `PORT_NAME); endmodule\n`endif\n")) {
        std::puts("INDEPENDENT-CATALOG fixture creation failed");
        return 1;
    }

    auto editor = vedit::editor::makeEditCoreProvider();
    vedit::app::ShellOptions options;
    options.projectRoot = root;
    options.stateDir = temp.filePath(u"state"_s);
    options.restoreSession = false;
    if (!writeFile(options.stateDir + u"/settings.toml"_s,
                   "\"tools.lsp_backend\" = \"slang\"\n\"tools.lint_engine\" = \"slang\"\n")) {
        return 1;
    }
    vedit::app::ApplicationShell shell(options);
    shell.editorArea()->setProvider(editor.get());
    auto *pane = shell.editorArea()->ensurePane();
    workspace::IntegrationOptions integration;
    integration.projectRoot = root;
    integration.stateDir = options.stateDir;
    workspace::installProject(shell, integration);
    workspace::installModuleTree(shell, integration);
    workspace::installDiagnostics(shell, integration);
    auto *model = workspace::projectModelForShell(shell);
    auto *controller = workspace::diagnosticsControllerForShell(shell);
    shell.show();
    QString error;
    QStringList savedClosure{left, right};
    if (savedMixed && stableSibling) {
        savedClosure.append(orderedOwner);
    }
    if (model == nullptr || controller == nullptr || !model->importFilelists({filelist}, &error)
        || !waitFor([&] {
            const auto closure = shell.property("vedit.moduleTree.closure").toMap();
            return model->files() == expectedFiles
                && shell.property("vedit.moduleTree.closureModules").toInt() == (stableSibling ? 4 : 3)
                && closure.value(parent).toStringList() == savedClosure;
        }) || !pane->openFile(parent, &error)) {
        std::printf("INDEPENDENT-CATALOG setup failed: %s\n", qPrintable(error));
        return 1;
    }
    auto *view = qobject_cast<KTextEditor::View *>(pane->editorWidget());
    if (view == nullptr) {
        return 1;
    }
    QString edited = QString::fromUtf8(saved);
    edited.replace(u"u_left (.configured_port"_s, u"u_left (.misspelled_left"_s);
    edited.replace(u"u_right (.configured_port"_s, u"u_right (.misspelled_right"_s);
    QStringList expectedCompilation{parent, left, right};
    if (mixed) {
        expectedCompilation.append(orderedOwner);
        if (savedMixed) {
            edited.replace(u"bad_extra_one"_s, u"bad_extra_after"_s);
        } else {
            edited.replace(u"endmodule\n"_s, QString::fromUtf8(mixedUses) + u"endmodule\n"_s);
        }
    }
    QStringList messages;
    const auto resolves = [&](bool dirty) {
        messages.clear();
        bool leftPort = false;
        bool rightPort = false;
        bool extraOne = false;
        bool extraTwo = false;
        for (const auto &row : controller->lowerRowsForFile(parent)) {
            messages.append(row.message);
            leftPort |= row.line == 1 && row.message.contains(u"misspelled_left");
            rightPort |= row.line == 2 && row.message.contains(u"misspelled_right");
            extraOne |= row.line == 3 && row.message.contains(
                savedMixed && dirty ? u"bad_extra_after" : u"bad_extra_one");
            extraTwo |= row.line == 4 && row.message.contains(u"bad_extra_two");
        }
        const QString displayed = messages.join(u'|');
        const bool expectedUnknowns = mixed
            ? extraOne && extraTwo && displayed.count(u"unknown module") == 2
                && displayed.contains(u"unknown module 'masked_child'")
                && displayed.contains(u"unknown module 'unimported_decoy'")
            : !displayed.contains(u"unknown module");
        return controller->analyzeWasDirty() == dirty
            && shell.property("vedit.diagnostics.slangCompilationFiles").toStringList() == expectedCompilation
            && (!dirty || (leftPort && rightPort && displayed.count(u"input port 'configured_port'") == 2))
            && (!stableSibling || displayed.contains(u"port 'bad_sibling' does not exist in 'stable_sibling'"))
            && expectedUnknowns;
    };
    const bool savedResolved = !savedMixed || waitFor([&] { return resolves(false); });
    if (savedMixed) {
        std::printf("SAVED-CATALOG resolved=%d rows=[%s]\n", savedResolved, qPrintable(messages.join(u'|')));
    }
    view->document()->setText(edited);
    const bool resolved = waitFor([&] { return resolves(true); });
    QFile disk(parent);
    const bool unchanged = disk.open(QIODevice::ReadOnly) && disk.readAll() == saved;
    const auto compilation = shell.property("vedit.diagnostics.slangCompilationFiles").toStringList();
    std::printf("INDEPENDENT-CATALOG resolved=%d unchanged=%d inputs=[%s] rows=[%s]\n",
                resolved, unchanged, qPrintable(compilation.join(u',')), qPrintable(messages.join(u'|')));
    return savedResolved && resolved && unchanged ? 0 : 1;
}

enum class MacroFailure { None, Active, Leaf };

int orderedMacroProviderOutline(const QString &compiler, MacroFailure failure = MacroFailure::None)
{
    const bool forceFailure = failure != MacroFailure::None;
    const bool deep = failure == MacroFailure::Leaf;
    QTemporaryDir temp;
    const QString root = temp.filePath(u"project"_s);
    const QString state = temp.filePath(u"state"_s);
    const QString filelist = root + u"/sources.f"_s;
    const QString first = root + u"/z_defines.sv"_s;
    const QString last = root + u"/a_override.sv"_s;
    const QString active = root + u"/active.sv"_s;
    const QString child = root + u"/child.sv"_s;
    const QString leaf = root + u"/leaf.sv"_s;
    const QString unrelated = root + u"/unrelated.sv"_s;
    QStringList orderedFiles{first, last};
    if (deep) {
        orderedFiles.append({leaf, child, unrelated});
    }
    orderedFiles.append(active);
    const QString packageLib = temp.filePath(u"appdir/lib"_s);
    const QString wrapper = temp.filePath(u"tools/slang"_s);
    const QString failureMarker = wrapper + u".fail"_s;
    QByteArray settings = "\"tools.lsp_backend\" = \"slang\"\n\"tools.lint_engine\" = \"slang\"\n";
    if (forceFailure) {
        QByteArray script = "#!/bin/sh\n";
        if (deep) {
            script += "if [ -f \"$0.fail\" ] && [ \"${1-}\" = -f ] "
                      "&& grep -Fq -- --macros-only \"$2\" && grep -Fq /a_override.sv \"$2\"; then\n";
        } else {
            script += "if [ -f \"$0.fail\" ] && { [ \"${2-}\" = --macros-only ] || "
                      "{ [ \"${1-}\" = -f ] && grep -Fq -- --macros-only \"$2\"; }; }; then\n";
        }
        script += "  : > \"$0.hit\"\n"
                  "  printf 'fixture could not open macro provider\\n' >&2\n"
                  "  exit 23\n"
                  "fi\n"
                  "exec \"$VEDIT_TEST_REAL_SLANG\" \"$@\"\n";
        if (!writeFile(wrapper, script) || !writeFile(failureMarker, "fail\n")
            || !QFile::setPermissions(wrapper, QFileDevice::ReadOwner | QFileDevice::ExeOwner)) {
            return 1;
        }
        settings += "\"tools.slang\" = \"" + wrapper.toUtf8() + "\"\n";
        qputenv("VEDIT_TEST_REAL_SLANG", QFile::encodeName(compiler));
    }
    const QByteArray payload = deep
        ? "  localparam USE_LEAF = 1;\n"
          "  child #(.USE_LEAF(USE_LEAF)) u_child();\n"
          "  logic [7:0] ordered_payload;\n"
          "  wire sink = ordered_payload[8];\n"
          "  if (USE_LEAF) begin : uses_leaf\n"
          "    wire leaf_sink = u_child.generated.u_leaf.payload[9];\n"
          "  end\n"
        : "  logic [`ORDERED_WIDTH-1:0] ordered_payload;\n"
          "  wire sink = ordered_payload[8];\n";
    if (!temp.isValid()
        || !writeFile(filelist, orderedFiles.join(u'\n').toUtf8() + '\n')
        || !writeFile(first, "`define ORDERED_WIDTH 3\n")
        || !writeFile(last, "`undef ORDERED_WIDTH\n`define ORDERED_WIDTH 8\n")
        || (deep && (!writeFile(leaf, "module leaf; logic [`ORDERED_WIDTH-1:0] payload; endmodule\n")
                     || !writeFile(child, "module child #(parameter USE_LEAF = 1);\n"
                                           "  if (USE_LEAF) begin : generated\n"
                                           "    leaf u_leaf();\n"
                                           "  end\n"
                                           "endmodule\n")
                     || !writeFile(unrelated, "module unrelated; unrelated_missing u_missing(); endmodule\n")))
        || !writeFile(active, "module active_outline;\n" + payload
                             + "  genuinely_missing u_missing();\n"
                               "endmodule\n")
        || !writeFile(state + u"/settings.toml"_s, settings)
        || (!forceFailure && !writeFile(packageLib + u"/libc.so.6"_s, "incompatible packaged libc\n"))) {
        std::puts("ORDERED-MACROS fixture creation failed");
        return 1;
    }

    // Apply the AppRun loader override after Qt starts. The invalid library
    // makes the host Slang process fail deterministically on any glibc version.
    if (!forceFailure) {
        qputenv("LD_LIBRARY_PATH", QFile::encodeName(packageLib));
        qputenv("LOCPATH", QFile::encodeName(temp.filePath(u"appdir/usr/lib/locale"_s)));
    }

    auto editor = vedit::editor::makeEditCoreProvider();
    vedit::app::ShellOptions options;
    options.projectRoot = root;
    options.stateDir = state;
    options.restoreSession = false;
    vedit::app::ApplicationShell shell(options);
    shell.editorArea()->setProvider(editor.get());
    auto *pane = shell.editorArea()->ensurePane();
    workspace::IntegrationOptions integration;
    integration.projectRoot = root;
    integration.stateDir = state;
    workspace::installProject(shell, integration);
    workspace::installModuleTree(shell, integration);
    workspace::installDiagnostics(shell, integration);
    auto *model = workspace::projectModelForShell(shell);
    auto *controller = workspace::diagnosticsControllerForShell(shell);
    shell.panels()->showPanel(u"outline"_s, &shell);
    shell.show();
    const auto *outline = shell.findChild<QTreeView *>(u"diagnosticsOutline"_s);
    auto *issues = shell.findChild<QTreeWidget *>(u"diagnosticsIssues"_s);
    const auto *panel = shell.findChild<diagnostics::DiagnosticsPanel *>();
    QString error;
    if (model == nullptr || controller == nullptr || outline == nullptr || issues == nullptr || panel == nullptr
        || !model->importFilelists({filelist}, &error) || !pane->openFile(active, &error)) {
        std::printf("ORDERED-MACROS setup failed: %s\n", qPrintable(error));
        return 1;
    }

    QStringList symbols;
    QString issueText;
    const auto readRows = [&] {
        symbols.clear();
        for (int row = 0; row < outline->model()->rowCount(); ++row) {
            symbols.append(outline->model()->index(row, 0).data().toString());
        }
        QStringList messages;
        for (QTreeWidgetItemIterator item(issues); *item != nullptr; ++item) {
            if ((*item)->parent() != nullptr) {
                messages.append((*item)->text(0));
            }
        }
        issueText = messages.join(u'|');
    };
    const auto libraryWarning = [&] {
        return panel->statusText().contains(u"Diagnostics may be incomplete")
            && panel->statusText().contains(u"fixture could not open macro provider");
    };
    if (deep) {
        const bool unused = pane->openFile(unrelated, &error) && waitFor([&] {
            readRows();
            return QFileInfo::exists(wrapper + u".hit"_s) && controller->outlineFile() == unrelated
                && controller->documentAnalysisAvailable() && controller->realtimeReason().isEmpty()
                && libraryWarning() && issueText.contains(u"unknown module 'unrelated_missing'");
        });
        const auto closure = shell.property("vedit.moduleTree.closure").toMap();
        const bool catalogChain = closure.value(active).toStringList() == QStringList{child}
            && closure.value(child).toStringList() == QStringList{leaf};
        std::printf("MACRO-UNUSED-ALIAS pass=%d catalog_chain=%d diagnostics=[%s]\n",
                    unused, catalogChain, qPrintable(issueText));
        if (!unused || !catalogChain || !pane->openFile(active, &error)) {
            return 1;
        }
    }
    QString expectedModule = u"active_outline"_s;
    if (forceFailure) {
        const auto sourceOnly = [&] {
            readRows();
            return model->files() == orderedFiles
                && symbols == QStringList{expectedModule} && issueText.isEmpty()
                && !controller->documentAnalysisAvailable() && controller->outlineFile() == active
                && !panel->countsWidget()->isVisible() && !panel->diagnosticsEmptyStateVisible()
                && outline->model()->index(0, 2).data().toInt() == 1
                && panel->statusText().contains(u"Source outline only")
                && panel->statusText().contains(u"fixture could not open macro provider");
        };
        const auto partial = [&](const QString &module, QStringView missing) {
            readRows();
            return model->files() == orderedFiles && controller->outlineFile() == active
                && controller->documentAnalysisAvailable() && panel->countsWidget()->isVisible()
                && libraryWarning() && symbols.contains(module) && symbols.contains(u"ordered_payload"_s)
                && issueText.contains(u"element 8 of 'logic[7:0]'") && issueText.contains(missing)
                && !issueText.contains(u"element 9 of 'logic[7:0]'");
        };
        const auto expectedFailure = [&] {
            return deep ? partial(expectedModule, u"unknown module 'genuinely_missing'") : sourceOnly();
        };
        const bool degraded = waitFor(expectedFailure);
        std::printf("MACRO-DEGRADED pass=%d symbols=[%s] reason='%s' status='%s' diagnostics=[%s]\n",
                    degraded, qPrintable(symbols.join(u',')), qPrintable(controller->realtimeReason()),
                    qPrintable(panel->statusText()), qPrintable(issueText));
        auto *view = qobject_cast<KTextEditor::View *>(pane->editorWidget());
        if (!degraded || view == nullptr) {
            return 1;
        }
        const QString saved = view->document()->text();
        if (deep) {
            QString disabled = saved;
            disabled.replace(expectedModule, u"disabled_outline"_s);
            disabled.replace(u"localparam USE_LEAF = 1;"_s, u"localparam USE_LEAF = 0;"_s);
            disabled.replace(u"genuinely_missing"_s, u"still_missing"_s);
            view->document()->setText(disabled);
            const bool live = waitFor([&] {
                return partial(u"disabled_outline"_s, u"unknown module 'still_missing'")
                    && controller->analyzeWasDirty() && !issueText.contains(u"unknown module 'leaf'")
                    && !issueText.contains(u"could not resolve hierarchical");
            });
            const bool aliasStillFailed = QFileInfo::exists(failureMarker);
            const bool savedLeaf = shell.property("vedit.moduleTree.closure").toMap().value(child)
                .toStringList() == QStringList{leaf};
            std::printf("MACRO-LEAF-DISABLED live=%d saved_leaf=%d fault=%d symbols=[%s] diagnostics=[%s] status='%s'\n",
                        live, savedLeaf, aliasStillFailed, qPrintable(symbols.join(u',')),
                        qPrintable(issueText), qPrintable(panel->statusText()));
            if (!live || !savedLeaf || !aliasStillFailed) {
                return 1;
            }
        }
        QString edited = saved;
        edited.replace(expectedModule, u"edited_outline"_s);
        expectedModule = u"edited_outline"_s;
        view->document()->setText(edited);
        const bool current = waitFor(expectedFailure);
        std::printf("MACRO-DEGRADED-EDIT pass=%d symbols=[%s] diagnostics=[%s]\n",
                    current, qPrintable(symbols.join(u',')), qPrintable(issueText));
        if (!current || !QFile::remove(failureMarker)) {
            return 1;
        }
        view->document()->setText(edited + u"// retry with the original providers\n"_s);
    }
    const bool complete = waitFor([&] {
        readRows();
        return model->files() == orderedFiles
            && (!deep || shell.property("vedit.diagnostics.slangCompilationFiles").toStringList()
                    == QStringList{child, active})
            && controller->documentAnalysisAvailable() && controller->realtimeReason().isEmpty()
            && !panel->statusText().contains(u"Source outline only")
            && !panel->statusText().contains(u"Diagnostics may be incomplete") && panel->countsWidget()->isVisible()
            && symbols.contains(expectedModule) && symbols.contains(u"ordered_payload"_s)
            && issueText.contains(u"element 8 of 'logic[7:0]'")
            && (!deep || issueText.contains(u"element 9 of 'logic[7:0]'"))
            && issueText.contains(u"unknown module 'genuinely_missing'")
            && !issueText.contains(u"unknown macro")
            && !issueText.contains(u"unknown module 'leaf'") && !issueText.contains(u"could not resolve hierarchical");
    });
    std::printf("ORDERED-MACROS pass=%d outline_rows=%lld symbols=[%s] reason='%s' status='%s' diagnostics=[%s]\n",
                complete, static_cast<long long>(symbols.size()), qPrintable(symbols.join(u',')),
                qPrintable(controller->realtimeReason()), qPrintable(panel->statusText()), qPrintable(issueText));
    return complete ? 0 : 1;
}

int scaledMacroProviderScope(const QString &compiler)
{
    QTemporaryDir temp;
    const QString nested = temp.filePath(QString(103, u'a') + u'/' + QString(103, u'b') + u'/' + QString(44, u'c'));
    const QString includeDir = u"include with 'quotes' $literal"_s;
    QStringList providers;
    qsizetype bytes = 0;
    for (int index = 1; index <= 8200; ++index) {
        const QString provider = nested + u'/' + QString::number(index) + u".sv"_s;
        const QByteArray definition = index == 8200 ? QByteArray("`include \"final.svh\"\n")
            : "`define SCALE_WIDTH " + QByteArray::number(index) + '\n';
        if (!temp.isValid() || !writeFile(provider, "`undef SCALE_WIDTH\n" + definition)) {
            return 1;
        }
        bytes += QFile::encodeName(provider).size() + 1;
        providers.append(provider);
    }
    if (!writeFile(temp.filePath(includeDir + u"/final.svh"_s), "`define SCALE_WIDTH 8200\n")) {
        return 1;
    }
    const QString active = temp.filePath(u"active.sv"_s);
    const auto context = diagnostics::ProjectRealtimeContext::prepare(
        providers + QStringList{active}, {}, {includeDir}, {}, compiler, temp.path());
    const auto scope = context.scope({active}, active, u"module top; logic [`SCALE_WIDTH-1:0] data; endmodule\n"_s,
                                     {includeDir}, {}, compiler, temp.path());
    const bool pass = scope.error.isEmpty() && scope.inheritedDefines == QStringList{u"SCALE_WIDTH=8200"_s};
    std::printf("MACRO-SCALE pass=%d providers=%lld path_bytes=%lld defines=[%s] reason='%s'\n",
                pass, static_cast<long long>(providers.size()), static_cast<long long>(bytes),
                qPrintable(scope.inheritedDefines.join(u',')), qPrintable(scope.error));
    return pass ? 0 : 1;
}

int orderedFallbackCandidateFanout(const QString &compiler)
{
    QTemporaryDir temp;
    const QString prefix = temp.filePath(u"prefix.sv"_s);
    const QString active = temp.filePath(u"active.sv"_s);
    if (!temp.isValid() || !writeFile(prefix, "`define ENABLE_FALLBACK\n")
        || !writeFile(active, "module active; endmodule\n")) {
        return 1;
    }
    QStringList files{prefix, active};
    QStringList expected{active};
    QStringList requested;
    for (int index = 0; index < 5; ++index) {
        const QString path = temp.filePath(u"decoy_"_s + QString::number(index) + u".sv"_s);
        if (!writeFile(path, "`ifdef MASKED\nmodule recovered_0; endmodule\n`endif\n")) {
            return 1;
        }
        files.append(path);
    }
    for (int index = 0; index < 10; ++index) {
        const QString name = u"recovered_"_s + QString::number(index);
        const QString path = temp.filePath(u"owner_"_s + QString::number(index) + u".sv"_s);
        if (!writeFile(path, "`ifdef ENABLE_FALLBACK\nmodule " + name.toUtf8() + "; endmodule\n`endif\n")) {
            return 1;
        }
        files.append(path);
        expected.append(path);
        requested.append(name);
    }
    const auto context = diagnostics::ProjectRealtimeContext::prepare(files, {}, {}, {}, compiler, temp.path(), true);
    const auto result = context.scope({active}, active, {}, {}, {}, compiler, temp.path(), requested);
    const bool correct = result.files == expected && result.unitFiles.size() == 20;
    std::printf("FALLBACK-FANOUT pass=%d visible=%lld candidates_first_name=6 sources=%lld\n", correct,
                static_cast<long long>(result.files.size() - 1), static_cast<long long>(files.size()));
    return correct ? 0 : 1;
}

int independentProtectionFanout(const QString &compiler, bool exhaustBudget = false)
{
    QTemporaryDir temp;
    QString probeCompiler = compiler;
    QString timeoutMarker;
    if (exhaustBudget) {
        probeCompiler = temp.filePath(u"tools/slang"_s);
        timeoutMarker = probeCompiler + u".hit"_s;
        const QByteArray script = "#!/bin/sh\n"
            "if [ \"${1-}\" = -f ] && grep -Fq -- --macros-only \"$2\" && [ ! -e \"$0.hit\" ]; then\n"
            "  : > \"$0.hit\"\n"
            "  exec sleep 8\n"
            "fi\n"
            "exec \"$VEDIT_TEST_REAL_SLANG\" \"$@\"\n";
        if (!temp.isValid() || !writeFile(probeCompiler, script)
            || !QFile::setPermissions(probeCompiler, QFileDevice::ReadOwner | QFileDevice::ExeOwner)) {
            return 1;
        }
        qputenv("VEDIT_TEST_REAL_SLANG", QFile::encodeName(compiler));
    }
    const QString prefix = temp.filePath(u"prefix.sv"_s);
    const QString parent = temp.filePath(u"parent.sv"_s);
    if (!temp.isValid() || !writeFile(prefix, "`define HIDE_CHILDREN\n")
        || !writeFile(parent, "module parent; child_16 u_last(); endmodule\n")) {
        return 1;
    }
    QStringList imported{prefix, parent};
    QStringList direct{parent};
    QVariantMap owners;
    for (int index = 0; index < 17; ++index) {
        const QString name = u"child_"_s + QString::number(index);
        const QString path = temp.filePath(name + u".sv"_s);
        if (!writeFile(path, "`ifndef HIDE_CHILDREN\nmodule " + name.toUtf8() + "; endmodule\n`endif\n")) {
            return 1;
        }
        imported.append(path);
        direct.append(path);
        owners.insert(name, path);
    }
    const auto context = diagnostics::ProjectRealtimeContext::prepare(
        imported, owners, {}, {}, probeCompiler, temp.path(), false, true);
    const auto result = context.scope(direct, parent, {}, {}, {}, probeCompiler, temp.path());
    const bool hit = !timeoutMarker.isEmpty() && QFileInfo::exists(timeoutMarker);
    const bool correct = result.files == direct && result.unitFiles.isEmpty() && result.error.isEmpty()
        && hit == exhaustBudget;
    std::printf("PROTECTION-FANOUT pass=%d deadline_fixture_hit=%d guarded=%lld ordered_units=%lld\n", correct, hit,
                static_cast<long long>(owners.size()), static_cast<long long>(result.unitFiles.size() / 2));
    return correct ? 0 : 1;
}

int coupledMacroProjection(const QString &compiler)
{
    QTemporaryDir temp;
    const QString provider = temp.filePath(u"provider.sv"_s);
    const QString owner = temp.filePath(u"shared.sv"_s);
    const QString parent = temp.filePath(u"parent.sv"_s);
    if (!temp.isValid() || !writeFile(provider, "`define A_MASK\n`define B_FEATURE\n")
        || !writeFile(owner, "`ifndef A_MASK\nmodule keep_me; endmodule\n`endif\n"
                             "module leaf(input logic a\n"
                             "`ifdef B_FEATURE\n`ifndef A_MASK\n, input logic ghost_io\n`endif\n`endif\n"
                             "); endmodule\n")
        || !writeFile(parent, "module top; keep_me u_keep(); leaf u_leaf(.a(1'b0)); endmodule\n")) {
        return 1;
    }
    const QVariantMap owners{{u"keep_me"_s, owner}, {u"leaf"_s, owner}, {u"top"_s, parent}};
    const auto context = diagnostics::ProjectRealtimeContext::prepare(
        {provider, owner, parent}, owners, {}, {}, compiler, temp.path(), true);
    const auto result = context.scope({owner, parent}, parent, {}, {}, {}, compiler, temp.path());
    const bool correct = result.files == QStringList{owner, parent} && result.error.isEmpty()
        && result.unitFiles.isEmpty();
    std::printf("COUPLED-PROJECTION pass=%d units=%lld\n", correct,
                static_cast<long long>(result.unitFiles.size() / 2));
    return correct ? 0 : 1;
}

enum class IoPreviewFault { None, Timeout, Oversized };

int conditionalIoRealtime(bool clean, const QString &compiler, IoPreviewFault fault = IoPreviewFault::None)
{
    QTemporaryDir temp;
    const QString root = temp.filePath(u"project"_s);
    const QString list = root + u"/top.f"_s;
    const QString active = root + u"/rtl/active.sv"_s;
    const QString owner = root + u"/rtl/io_payload.sv"_s;
    QByteArray ownerText = "module qa_io(input logic a\n"
        "`ifdef T57_FEATURE\n, input logic feature_in, output logic feature_out\n`endif\n"
        "`ifdef T57_REMOVED\n, input logic removed_io\n`endif\n"
        "`ifdef T57_AFTER\n, input logic late_io\n`endif\n"
        "`ifdef T57_PROJECT\n, input logic explicit_io\n`endif\n"
        ");\nendmodule\n";
    if (!clean) {
        ownerText += "`ifndef T57_HIDE\nmodule qa_guarded(input logic a); endmodule\n`endif\n";
    }
    const QByteArray base = "`default_nettype none\nmodule qa_top(input logic a);\n";
    QByteArray featured = base + "logic out_pin;\n"
        "`ifdef T57_FEATURE\nlogic active_net;\n`endif\nassign active_net = a;\n"
        "qa_io u_feature(.a(a), .feature_in(a), .feature_out(out_pin), .explicit_io(a));\n"
        "qa_io u_negative(.a(a), .bad_saved(a), .removed_io(a), .late_io(a));\n"
        "`ifdef T57_REMOVED\nqa_unexpected u_unexpected();\n`endif\n"
        "qa_missing u_missing();\n";
    if (!clean) {
        featured += "qa_guarded u_guarded(.a(a));\n";
    }
    featured += "endmodule\n`default_nettype wire\n";
    const QByteArray saved = clean ? base + "qa_io u_base(.a(a));\nendmodule\n`default_nettype wire\n" : featured;
    if (!temp.isValid() || !writeFile(list, "-f lists/one.f\n")
        || !writeFile(root + u"/lists/one.f"_s, "-f nested/two.f\n")
        || !writeFile(root + u"/lists/nested/two.f"_s, "-f deep/three.f\n")
        || !writeFile(root + u"/lists/nested/deep/three.f"_s,
            "+incdir+../../../headers\n+define+T57_PROJECT=1+T57_REMOVED=1\n"
            "../../../rtl/prefix.sv\n../../../rtl/io_payload.sv\n../../../rtl/after.sv\n../../../rtl/active.sv\n")
        || !writeFile(root + u"/rtl/prefix.sv"_s, "`include \"flags.svh\"\n`define T57_HIDE\n`undef T57_REMOVED\n")
        || !writeFile(root + u"/rtl/after.sv"_s, "`define T57_AFTER\n")
        || !writeFile(root + u"/headers/flags.svh"_s, "`define T57_FEATURE\n")
        || !writeFile(owner, ownerText) || !writeFile(active, saved)) {
        return 1;
    }
    QByteArray settings = "\"tools.lsp_backend\" = \"slang\"\n\"tools.lint_engine\" = \"slang\"\n";
    QString previewMarker;
    if (fault != IoPreviewFault::None) {
        const QString wrapper = temp.filePath(u"tools/slang"_s);
        previewMarker = wrapper + u".hit"_s;
        QByteArray script = "#!/bin/sh\n"
            "if [ \"${1-}\" = -f ] && grep -Fqx -- \"'-E'\" \"$2\"; then\n"
            "  unit=$(awk '/^\\047-C\\047$/{getline; print substr($0,2,length($0)-2); exit}' \"$2\")\n"
            "  if [ -r \"$unit\" ] && grep -Fq /io_payload.sv \"$unit\"; then\n"
            "    : > \"$0.hit\"\n";
        script += fault == IoPreviewFault::Timeout ? "    exec sleep 8\n" : "    exec head -c 4194305 /dev/zero\n";
        script += "  fi\nfi\nexec \"$VEDIT_TEST_REAL_SLANG\" \"$@\"\n";
        if (!writeFile(wrapper, script) || !QFile::setPermissions(wrapper, QFileDevice::ReadOwner | QFileDevice::ExeOwner)) {
            return 1;
        }
        settings += "\"tools.slang\" = \"" + wrapper.toUtf8() + "\"\n";
        qputenv("VEDIT_TEST_REAL_SLANG", QFile::encodeName(compiler));
    }
    auto editor = vedit::editor::makeEditCoreProvider();
    vedit::app::ShellOptions options;
    options.projectRoot = root;
    options.stateDir = temp.filePath(u"state"_s);
    options.restoreSession = false;
    if (!writeFile(options.stateDir + u"/settings.toml"_s, settings)) {
        return 1;
    }
    vedit::app::ApplicationShell shell(options);
    shell.editorArea()->setProvider(editor.get());
    auto *pane = shell.editorArea()->ensurePane();
    workspace::IntegrationOptions integration;
    integration.projectRoot = root;
    integration.stateDir = options.stateDir;
    workspace::installProject(shell, integration);
    workspace::installModuleTree(shell, integration);
    workspace::installDiagnostics(shell, integration);
    auto *model = workspace::projectModelForShell(shell);
    auto *controller = workspace::diagnosticsControllerForShell(shell);
    shell.show();
    QString error;
    if (!model || !controller || !model->importFilelists({list}, &error) || !pane->openFile(active, &error)) {
        return 1;
    }
    model->setTop(u"qa_top"_s);
    QString messages;
    const auto updateMessages = [&] {
        QStringList rows;
        for (const auto &row : controller->lowerRowsForFile(active)) {
            rows.append(row.message);
        }
        messages = rows.join(u'|');
    };
    const auto verify = [&](bool edited) {
        updateMessages();
        const bool genuine = messages.contains(edited ? u"port 'bad_after'" : u"port 'bad_saved'")
            && messages.contains(u"port 'late_io'") && messages.contains(u"unknown module 'qa_missing'");
        if (fault != IoPreviewFault::None) {
            return QFileInfo::exists(previewMarker) && controller->documentAnalysisAvailable() && genuine;
        }
        return shell.property("vedit.moduleTree.cleanIndependentUnits").toBool() == clean && genuine
            && messages.contains(u"port 'removed_io'") && !messages.contains(u"unknown module 'qa_guarded'")
            && !messages.contains(u"unknown module 'qa_unexpected'")
            && !messages.contains(u"port 'feature_in' does not exist") && !messages.contains(u"port 'feature_out' does not exist")
            && !messages.contains(u"port 'explicit_io' does not exist") && !messages.contains(u"undeclared identifier 'active_net'");
    };
    const bool opened = clean ? waitFor([&] {
        return shell.property("vedit.moduleTree.cleanIndependentUnits").toBool() && controller->documentAnalysisAvailable();
    }) : waitFor([&] { return verify(false); });
    std::printf("CONDITIONAL-IO clean=%d saved=%d rows=[%s]\n", clean, opened, qPrintable(messages));
    auto *view = qobject_cast<KTextEditor::View *>(pane->editorWidget());
    if (!view) {
        return 1;
    }
    view->document()->setText(QString::fromUtf8(featured).replace(u"bad_saved"_s, u"bad_after"_s));
    const bool edited = waitFor([&] { return verify(true); });
    QFile disk(active);
    const bool unchanged = disk.open(QIODevice::ReadOnly) && disk.readAll() == saved;
    std::printf("CONDITIONAL-IO clean=%d fault=%d edited=%d unchanged=%d rows=[%s]\n",
        clean, static_cast<int>(fault), edited, unchanged, qPrintable(messages));
    if (!opened || !edited || !unchanged) {
        return 1;
    }
    if (clean && fault == IoPreviewFault::None) {
        const qint64 cutoff = shell.property("vedit.moduleTree.sourceCutoffMs").toLongLong();
        if (!writeFile(root + u"/headers/flags.svh"_s, "`undef T57_FEATURE\n")) {
            return 1;
        }
        model->refreshFromPanel();
        const bool refreshed = waitFor([&] {
            updateMessages();
            return shell.property("vedit.moduleTree.sourceCutoffMs").toLongLong() > cutoff
                && model->top() == u"qa_top" && messages.contains(u"port 'feature_in' does not exist")
                && messages.contains(u"port 'feature_out' does not exist")
                && messages.contains(u"undeclared identifier 'active_net'")
                && messages.contains(u"unknown module 'qa_missing'");
        });
        std::printf("CONDITIONAL-IO-REFRESH undef=%d rows=[%s]\n", refreshed, qPrintable(messages));
        return refreshed ? 0 : 1;
    }
    return 0;
}

int includedParentRealtime(bool useAlias)
{
    QTemporaryDir temp;
    const QString root = temp.filePath(u"project"_s);
    const QString list = root + u"/top.f"_s;
    const QString wrapper = root + u"/rtl/wrapper.v"_s;
    const QString physicalParent = root + u"/headers/parent_body.v"_s;
    const QString parent = useAlias ? root + u"/headers/renamed_parent.v"_s : physicalParent;
    const QString child = root + u"/rtl/nonmatching_child_owner.v"_s;
    const QString outside = root + u"/headers/loose_copy.v"_s;
    QByteArray saved = "module t40_top(input wire a);\n"
                       "  wire [`T40_WRAPPER_WIDTH-1:0] scope_control;\n";
    saved += QByteArray("  // source padding for the late instantiation\n").repeated(12700);
    saved += "t40_late_child\n#(\n  .P(2)\n) u_actual (\n  .a(a),\n  .bad_saved(a)\n);\n"
             "t40_true_missing u_missing();\nendmodule\n";
    if (!temp.isValid() || !writeFile(list, "-f lists/inputs.f\n")
        || !writeFile(root + u"/lists/inputs.f"_s,
                      "+incdir+../headers\n+define+T40_ENABLE=1\n../rtl/wrapper.v\n../rtl/nonmatching_child_owner.v\n")
        || !writeFile(wrapper, "`define T40_WRAPPER_WIDTH 8\n`include \"parent_body.v\"\n")
        || !writeFile(physicalParent, saved) || !writeFile(outside, saved)
        || (useAlias && !QFile::link(physicalParent, parent))
        || !writeFile(child, "`ifdef T40_ENABLE\nmodule t40_leaf(input wire a); endmodule\n"
                              "module t40_late_child #(parameter P = 1)(input wire a);\n"
                              "  t40_leaf u_leaf(.a(a));\n  t40_leaf u_leaf2(.a(a));\nendmodule\n`endif\n")) {
        return 1;
    }
    auto editor = vedit::editor::makeEditCoreProvider();
    vedit::app::ShellOptions options;
    options.projectRoot = root;
    options.stateDir = temp.filePath(u"state"_s);
    options.restoreSession = false;
    if (!writeFile(options.stateDir + u"/settings.toml"_s,
                   "\"tools.lsp_backend\" = \"slang\"\n\"tools.lint_engine\" = \"slang\"\n")) {
        return 1;
    }
    vedit::app::ApplicationShell shell(options);
    shell.editorArea()->setProvider(editor.get());
    auto *pane = shell.editorArea()->ensurePane();
    workspace::IntegrationOptions integration;
    integration.projectRoot = root;
    integration.stateDir = options.stateDir;
    workspace::installProject(shell, integration);
    workspace::installModuleTree(shell, integration);
    workspace::installDiagnostics(shell, integration);
    auto *model = workspace::projectModelForShell(shell);
    auto *controller = workspace::diagnosticsControllerForShell(shell);
    shell.show();
    QString error;
    if (model == nullptr || controller == nullptr || !pane->openFile(parent, &error)
        || !model->importFilelists({list}, &error)) {
        std::printf("INCLUDED-PARENT setup failed: %s\n", qPrintable(error));
        return 1;
    }
    const auto text = [&](const QString &path) {
        QStringList messages;
        for (const auto &row : controller->lowerRowsForFile(path)) {
            messages.append(QString::number(row.line + 1) + u':' + row.message);
        }
        return messages.join(u'|');
    };
    const auto contextual = [&](QStringView port) {
        const QString messages = text(parent);
        const auto context = shell.property("vedit.diagnostics.slangCompilationFiles").toStringList();
        return model->files() == QStringList{wrapper, child} && context == QStringList{wrapper, child}
            && messages.contains(port) && messages.contains(u"12710:unknown module 't40_true_missing'")
            && !messages.contains(u"unknown module 't40_late_child'") && !messages.contains(u"unknown macro");
    };
    const bool opened = waitFor([&] { return contextual(u"12708:port 'bad_saved'"); });
    const bool catalogued = shell.property("vedit.moduleTree.closure").toMap().value(wrapper).toStringList()
        == QStringList{child};
    std::printf("INCLUDED-PARENT saved=%d catalogued=%d rows=[%s]\n", opened, catalogued, qPrintable(text(parent)));
    if (!catalogued || !pane->openFile(outside, &error)) {
        return 1;
    }
    const bool isolated = waitFor([&] {
        const QString messages = text(outside);
        return shell.property("vedit.diagnostics.slangCompilationFiles").toStringList().isEmpty()
            && messages.contains(u"12703:unknown module 't40_late_child'")
            && messages.contains(u"12710:unknown module 't40_true_missing'");
    });
    if (!pane->openFile(parent, &error)) {
        return 1;
    }
    auto *view = qobject_cast<KTextEditor::View *>(pane->editorWidget());
    if (view == nullptr) {
        return 1;
    }
    view->document()->setText(QString::fromUtf8(saved).replace(u"bad_saved"_s, u"bad_edited"_s));
    const bool edited = waitFor([&] { return contextual(u"12708:port 'bad_edited'"); });
    QFile disk(parent);
    const bool unchanged = disk.open(QIODevice::ReadOnly) && disk.readAll() == saved;
    std::printf("INCLUDED-PARENT edited=%d isolated=%d unchanged=%d rows=[%s]\n",
                edited, isolated, unchanged, qPrintable(text(parent)));
    return opened && edited && isolated && unchanged ? 0 : 1;
}

int hierarchicalImportedLint()
{
    QTemporaryDir temp;
    const QString root = temp.filePath(u"project"_s);
    const QString state = temp.filePath(u"state"_s);
    const auto path = [&root](const QString &name) { return root + u'/' + name; };
    const QString filelist = path(u"sources.f"_s);
    const QString lower = path(u"rtl/lower.sv"_s);
    const QString deep = path(u"rtl/chain23.sv"_s);
    const QString outside = path(u"rtl/unimported.sv"_s);
    const QString extra = path(u"rtl/on_edit.sv"_s);
    const QString macros = path(u"rtl/prior_macros.sv"_s);
    const QString childMacros = path(u"rtl/child_macros.sv"_s);
    const QString grandMacros = path(u"rtl/grand_macros.sv"_s);
    QByteArray broadFiles;
    QByteArray lowerText = "`define CONTEXT_HEADER \"context.svh\"\n"
                           "module lower;\n"
                           "  `include `CONTEXT_HEADER\n"
                           "  `ifndef PROJECT_CONFIG_MACRO\n"
                           "    config_macro_missing u_config();\n"
                           "  `endif\n"
                           "  logic [`INHERITED_WIDTH-1:0] uses_inherited;\n"
                           "  chain0 u_chain();\n"
                           "  wire [3:0] deeper = u_chain.u_child.payload;\n"
                           "  outside_filelist u_outside();\n";
    QStringList orderedFiles{macros, path(u"rtl/top.sv"_s), lower, path(u"rtl/z_pkg.sv"_s),
                             extra, childMacros};
    QStringList directScope{lower};
    for (int index = 139; index >= 0; --index) {
        const QByteArray name = "branch" + QByteArray::number(index);
        const QByteArray entry = "rtl/" + name + ".sv";
        broadFiles += "../" + entry + '\n';
        const QString source = path(QString::fromUtf8(entry));
        orderedFiles.append(source);
        directScope.append(source);
        QByteArray connection = "(.correct(1'b0));\n";
        QByteArray port = "(input logic correct); endmodule\n";
        if (index == 0) {
            connection = "(.deep_bad_port(1'b0));\n";
        } else if (index == 139) {
            connection = "(.correct(uses_inherited));\n";
            port = "(input logic [`INHERITED_WIDTH-1:0] correct); endmodule\n";
        }
        lowerText += "  " + name + " u_" + name + connection;
        if (!writeFile(source, "module " + name + port)) {
            return 1;
        }
    }
    for (int index = 0; index <= 23; ++index) {
        if (index == 1) {
            broadFiles += "../rtl/grand_macros.sv\n";
            orderedFiles.append(grandMacros);
        }
        const QByteArray name = "chain" + QByteArray::number(index);
        const QByteArray entry = "rtl/" + name + ".sv";
        const QByteArray child = index == 23 ? "genuine_deep_error" : "chain" + QByteArray::number(index + 1);
        broadFiles += "../" + entry + '\n';
        const QString source = path(QString::fromUtf8(entry));
        orderedFiles.append(source);
        if (index == 0) {
            directScope.append(source);
        }
        const QByteArray payload = index == 1
            ? "`ifdef GRAND_PAYLOAD\nwire [3:0] payload = 4'b0;\n`endif\n" : "";
        if (!writeFile(source, "module " + name + "; " + child + " u_child();\n"
                               + payload + "endmodule\n")) {
            return 1;
        }
    }
    if (!temp.isValid()
        || !writeFile(filelist, "rtl/prior_macros.sv\nrtl/top.sv\nrtl/lower.sv\n-F lists/children.f\n")
        || !writeFile(path(u"lists/children.f"_s), "../rtl/z_pkg.sv\n../rtl/on_edit.sv\n"
                      "../rtl/child_macros.sv\n-F broad.f\n")
        || !writeFile(macros, "`define MACRO_HEADER \"prior.svh\"\n`include `MACRO_HEADER\n")
        || !writeFile(path(u"include/prior.svh"_s), "`define INHERITED_WIDTH 4\n")
        || !writeFile(childMacros, "`undef INHERITED_WIDTH\n`define INHERITED_WIDTH 8\n")
        || !writeFile(grandMacros, "`define GRAND_PAYLOAD\n")
        || !writeFile(extra, "module on_edit(input logic correct); endmodule\n")
        || !writeFile(path(u"lists/broad.f"_s), "+define+NESTED_FILELIST_MACRO\n+incdir+../include\n" + broadFiles)
        || !writeFile(path(u"vedit.toml"_s), "[project]\ndefines = [\"PROJECT_CONFIG_MACRO\"]\n")
        || !writeFile(path(u"rtl/top.sv"_s), "module top; lower u_lower(); endmodule\n")
        || !writeFile(path(u"rtl/z_pkg.sv"_s), "package build_pkg; typedef logic bit_t; endpackage\n")
        || !writeFile(path(u"include/context.svh"_s), "`ifdef NESTED_FILELIST_MACRO\n"
                      "  build_pkg::bit_t compiled_with_project;\n"
                      "`else\n"
                      "  filelist_macro_missing u_macro();\n"
                      "`endif\n")
        || !writeFile(outside, "module outside_filelist; endmodule\n")
        || !writeFile(lower, lowerText + "endmodule\n")
        || !writeFile(state + u"/settings.toml"_s,
                      "\"tools.lsp_backend\" = \"slang\"\n\"tools.lint_engine\" = \"slang\"\n")) {
        std::puts("HIERARCHY fixture creation failed");
        return 1;
    }

    auto editor = vedit::editor::makeEditCoreProvider();
    vedit::app::ShellOptions options;
    options.projectRoot = root;
    options.stateDir = state;
    options.restoreSession = false;
    vedit::app::ApplicationShell shell(options);
    shell.editorArea()->setProvider(editor.get());
    auto *pane = shell.editorArea()->ensurePane();
    workspace::IntegrationOptions integration;
    integration.projectRoot = root;
    integration.stateDir = state;
    workspace::installProject(shell, integration);
    auto *model = workspace::projectModelForShell(shell);
    workspace::installModuleTree(shell, integration);
    workspace::installDiagnostics(shell, integration);
    auto *controller = workspace::diagnosticsControllerForShell(shell);
    shell.resize(1050, 700);
    shell.show();
    QString error;
    if (model == nullptr || controller == nullptr || !model->importFilelists({filelist}, &error)
        || !waitFor([&] { return !model->isPending() && model->files().size() == orderedFiles.size(); })
        || !pane->openFile(outside, &error) || !pane->openFile(lower, &error)) {
        std::printf("HIERARCHY setup failed files=%lld expected=%lld error=%s\n",
                    static_cast<long long>(model == nullptr ? 0 : model->files().size()),
                    static_cast<long long>(orderedFiles.size()), qPrintable(error));
        return 1;
    }
    const bool expanded = model->files() == orderedFiles
        && model->defines().contains(u"NESTED_FILELIST_MACRO"_s)
        && model->defines().contains(u"PROJECT_CONFIG_MACRO"_s);
    const auto messages = [&](const QString &source) {
        QStringList rows;
        for (const auto &row : controller->lowerRowsForFile(source)) {
            rows.append(row.message);
        }
        return rows.join(u'|');
    };
    const auto operands = [&] {
        return shell.property("vedit.diagnostics.slangCompilationFiles").toStringList();
    };
    const bool lowerReady = waitFor([&] {
        const QString rows = messages(lower);
        return rows.contains(u"deep_bad_port") && rows.contains(u"unknown module 'outside_filelist'")
            && !rows.contains(u"unknown module 'branch") && !rows.contains(u"unknown module 'chain")
            && !rows.contains(u"genuine_deep_error") && !rows.contains(u"config_macro_missing")
            && !rows.contains(u"filelist_macro_missing") && !rows.contains(u"build_pkg")
            && !rows.contains(u"context.svh") && !rows.contains(u"unknown macro")
            && !rows.contains(u"could not resolve hierarchical path name 'payload'")
            && rows.contains(u"expands from 4 to 8 bits")
            && operands() == directScope && controller->session().filesExpected == directScope.size();
    });
    std::printf("HIERARCHY lower expanded=%d ready=%d files=%d rows=[%s]\n", expanded, lowerReady,
                controller->session().filesExpected, qPrintable(messages(lower)));
    const bool deepReady = pane->openFile(deep, &error) && waitFor([&] {
        return controller->analyzeFileName() == deep && messages(deep).contains(u"genuine_deep_error")
            && !messages(deep).contains(u"deep_bad_port") && operands() == QStringList{deep};
    });
    std::printf("HIERARCHY deep ready=%d files=%lld rows=[%s]\n", deepReady,
                static_cast<long long>(operands().size()), qPrintable(messages(deep)));
    pane->setActiveTab(pane->tabIndexForPath(lower));
    const bool returned = waitFor([&] {
        return controller->analyzeFileName() == lower && messages(lower).contains(u"deep_bad_port")
            && operands() == directScope;
    });

    // Manual Slang lint uses --lint-only. Exercise a syntax diagnostic after
    // the realtime hierarchy checks, which need a syntactically intact build.
    auto *manual = shell.commands()->action(u"project.lint"_s);
    if (manual == nullptr || controller->projectPassSerial() != 0
        || !writeFile(deep, "module chain23; logic manual_deep_syntax\nendmodule\n")) {
        return 1;
    }
    manual->trigger();
    const bool linted = waitFor([&] {
        return controller->projectPassSerial() > 0 && !controller->projectPassRunning();
    });
    const auto projectRows = controller->upperLayerDiagnostics();
    const auto hasProjectRow = [&](const QString &source, QStringView message) {
        return std::any_of(projectRows.cbegin(), projectRows.cend(), [&](const auto &row) {
            return row.file == source && row.message.contains(message);
        });
    };
    const bool manualReady = linted && controller->projectPassFileCount() == orderedFiles.size()
        && hasProjectRow(deep, u"expected ';'") && !hasProjectRow(outside, u"expected ';'");
    std::printf("HIERARCHY manual ready=%d files=%d rows=%lld\n", manualReady,
                controller->projectPassFileCount(), static_cast<long long>(projectRows.size()));

    auto *view = qobject_cast<KTextEditor::View *>(pane->editorWidget());
    if (!returned || view == nullptr) {
        return 1;
    }
    QByteArray edited = lowerText + "endmodule\n";
    edited.replace("branch0 u_branch0(.deep_bad_port(1'b0))", "on_edit u_edit(.edited_bad_port(1'b0))");
    view->document()->setText(QString::fromUtf8(edited));
    QStringList editedScope = directScope;
    editedScope.removeOne(path(u"rtl/branch0.sv"_s));
    editedScope.insert(1, extra);
    const bool switchedChild = waitFor([&] {
        return controller->analyzeWasDirty() && operands() == editedScope
            && messages(lower).contains(u"edited_bad_port") && !messages(lower).contains(u"deep_bad_port");
    });
    const quint64 starts = controller->lspStartCount();
    edited.replace("edited_bad_port", "correct");
    view->document()->setText(QString::fromUtf8(edited));
    const bool reused = switchedChild && waitFor([&] {
        return operands() == editedScope && messages(lower).contains(u"unknown module 'outside_filelist'")
            && !messages(lower).contains(u"edited_bad_port") && !messages(lower).contains(u"unknown macro");
    }) && controller->lspStartCount() == starts;
    std::printf("HIERARCHY edited child=%d context-reused=%d rows=[%s]\n", switchedChild, reused,
                qPrintable(messages(lower)));
    return expanded && lowerReady && deepReady && manualReady && reused ? 0 : 1;
}

int stressRealtimeEdits()
{
    QTemporaryDir temp;
    const QString root = temp.filePath(u"project"_s);
    const QString state = temp.filePath(u"state"_s);
    const QString large = root + u"/large.sv"_s;
    const QString other = root + u"/other.sv"_s;
    const QByteArray body = QByteArray("module stress_top;\n  missing_ u_missing ();\n")
        + QByteArray("  // synthetic RTL fixture padding\n").repeated(45000) + "endmodule\n";
    if (!temp.isValid() || !writeFile(large, body)
        || !writeFile(other, "module other; unconnected_other u(); endmodule\n")
        || !writeFile(state + u"/settings.toml"_s, "\"tools.lsp_backend\" = \"slang\"\n")) {
        return 1;
    }

    vedit::app::ShellOptions options;
    options.projectRoot = root;
    options.stateDir = state;
    options.restoreSession = false;
    vedit::app::ApplicationShell shell(options);
    shell.setEditorProvider(vedit::editor::makeEditCoreProvider());
    auto *pane = shell.editorArea()->ensurePane();
    workspace::IntegrationOptions integration;
    integration.projectRoot = root;
    integration.stateDir = state;
    workspace::installProject(shell, integration);
    workspace::installDiagnostics(shell, integration);
    auto *controller = workspace::diagnosticsControllerForShell(shell);
    shell.resize(1050, 700);
    shell.show();
    QString error;
    QElapsedTimer elapsed;
    elapsed.start();
    if (controller == nullptr || !pane->openFile(large, &error)) {
        return 1;
    }
    const qint64 openMs = elapsed.elapsed();
    auto *view = vedit::editor::viewFor(pane->editorWidget());
    if (view == nullptr) {
        return 1;
    }
    auto *document = view->document();
    const auto send = [&view](const QString &text) {
        auto *target = view->focusProxy() != nullptr ? view->focusProxy() : view;
        QKeyEvent event(QEvent::KeyPress, 0, Qt::NoModifier, text);
        QApplication::sendEvent(target, &event);
    };
    const auto hasDiagnostic = [&](const QString &path, QStringView word) {
        const auto rows = controller->lowerRowsForFile(path);
        return std::any_of(rows.cbegin(), rows.cend(), [&](const auto &row) { return row.message.contains(word); });
    };
    qint64 previous = elapsed.elapsed();
    qint64 maxGap = 0;
    qint64 slowestInput = 0;
    QTimer heartbeat;
    heartbeat.setTimerType(Qt::PreciseTimer);
    QObject::connect(&heartbeat, &QTimer::timeout, &shell, [&] {
        const qint64 now = elapsed.elapsed();
        maxGap = std::max(maxGap, now - previous);
        previous = now;
    });
    heartbeat.start(10);
    view->setCursorPosition(KTextEditor::Cursor(1, 10));
    const auto type = [&](const QString &text) {
        const qint64 start = elapsed.elapsed();
        send(text);
        slowestInput = std::max(slowestInput, elapsed.elapsed() - start);
    };
    type(u"first"_s);
    const bool immediate = document->line(1).contains(u"missing_first");
    const bool starting = waitFor([&] { return controller->analyzeFileName() == large; });
    const bool workerBusy = controller->session().state == diagnostics::BackendState::Reparsing;
    const quint64 before = controller->analysisCount();
    for (const QString &suffix : {u"_a"_s, u"_b"_s, u"_c"_s, u"_latest"_s}) {
        type(suffix);
        const qint64 until = elapsed.elapsed() + 35;
        waitFor([&] { return elapsed.elapsed() >= until; }, 120);
    }
    const bool typed = document->line(1).contains(u"missing_first_a_b_c_latest");
    const qint64 lastInput = elapsed.elapsed();
    bool stale = false;
    const bool latest = waitFor([&] {
        const auto rows = controller->lowerRowsForFile(large);
        stale = stale || std::any_of(rows.cbegin(), rows.cend(), [](const auto &row) {
            return row.message.contains(u"missing_") && !row.message.contains(u"missing_first_a_b_c_latest");
        });
        return hasDiagnostic(large, u"missing_first_a_b_c_latest");
    }, 15000);
    const qint64 diagnosticMs = elapsed.elapsed() - lastInput;
    const quint64 burstAnalyses = controller->analysisCount() - before;
    const bool editedAgain = document->line(1).contains(u"_latest");
    type(u"_closed"_s);
    const bool invalidated = controller->lowerRowsForFile(large).isEmpty();
    const int index = pane->activeTabIndex();
    pane->setOnTabCloseRequested([](auto *, int) { return vedit::app::SaveDecision::Discard; });
    const bool switched = pane->openFile(other, &error) && pane->closeTab(index);
    const bool newTab = switched && waitFor([&] {
        return controller->analyzeFileName() == other && hasDiagnostic(other, u"unconnected_other");
    }, 15000) && controller->lowerRowsForFile(large).isEmpty();
    QFile disk(large);
    const bool unchanged = disk.open(QIODevice::ReadOnly) && disk.readAll() == body;
    const bool manual = controller->projectPassSerial() == 0;
    std::printf("REALTIME-STRESS lines=45003 open_ms=%lld largest_key_ms=%lld gui_gap_ms=%lld "
                "latest_diagnostic_ms=%lld burst_analyses=%llu immediate=%d worker_busy=%d typed=%d latest=%d "
                "stale=%d cleared=%d switched=%d unsaved=%d manual_only=%d\n",
                static_cast<long long>(openMs), static_cast<long long>(slowestInput),
                static_cast<long long>(maxGap), static_cast<long long>(diagnosticMs),
                static_cast<unsigned long long>(burstAnalyses), immediate, workerBusy, typed, latest,
                stale, invalidated, newTab, unchanged, manual);
    return immediate && starting && workerBusy && typed && latest && !stale && burstAnalyses == 1 && editedAgain
        && invalidated && newTab && unchanged && manual ? 0 : 1;
}
} // namespace

int main(int argc, char **argv)
{
    vedit_runtime_init();
    QApplication qt(argc, argv);
    const auto tools = diagnostics::resolveToolchain(diagnostics::applicationToolchainContext());
    if (qt.arguments().contains(u"--reparse-fallback"_s)) {
        if (!tools.slang.found()) {
            std::puts("SKIP: requires slang");
            return 77;
        }
        return importedReparseFallback();
    }
    if (qt.arguments().contains(u"--ordered-macro-scale"_s)
        || qt.arguments().contains(u"--fallback-candidate-fanout"_s)
        || qt.arguments().contains(u"--independent-protection-fanout"_s)
        || qt.arguments().contains(u"--independent-protection-timeout"_s)) {
        if (!tools.slang.found()) {
            std::puts("SKIP: requires slang");
            return 77;
        }
        if (qt.arguments().contains(u"--ordered-macro-scale"_s)) {
            return scaledMacroProviderScope(tools.slang.path);
        }
        return qt.arguments().contains(u"--fallback-candidate-fanout"_s)
            ? orderedFallbackCandidateFanout(tools.slang.path)
            : independentProtectionFanout(tools.slang.path,
                                          qt.arguments().contains(u"--independent-protection-timeout"_s));
    }
    if (!tools.slang.found() || !tools.slangServer.found()) {
        std::puts("SKIP: requires slang and slang-server");
        return 77;
    }
    if (qt.arguments().contains(u"--dirty-catalog-failure"_s)) {
        return dirtyBufferAfterCatalogFailure();
    }
    if (qt.arguments().contains(u"--hierarchical"_s)) {
        return hierarchicalImportedLint();
    }
    if (qt.arguments().contains(u"--coupled-macro-projection"_s)) {
        return coupledMacroProjection(tools.slang.path);
    }
    if (qt.arguments().contains(u"--conditional-io-timeout"_s)) {
        return conditionalIoRealtime(true, tools.slang.path, IoPreviewFault::Timeout);
    }
    if (qt.arguments().contains(u"--conditional-io-oversized"_s)) {
        return conditionalIoRealtime(true, tools.slang.path, IoPreviewFault::Oversized);
    }
    if (qt.arguments().contains(u"--conditional-io"_s) || qt.arguments().contains(u"--conditional-io-clean"_s)) {
        return conditionalIoRealtime(qt.arguments().contains(u"--conditional-io-clean"_s), tools.slang.path);
    }
    if (qt.arguments().contains(u"--included-parent"_s)
        || qt.arguments().contains(u"--included-parent-alias"_s)) {
        return includedParentRealtime(qt.arguments().contains(u"--included-parent-alias"_s));
    }
    if (qt.arguments().contains(u"--independent-catalog-children"_s)) {
        return independentCatalogChildren();
    }
    if (qt.arguments().contains(u"--mixed-catalog-children"_s)) {
        return independentCatalogChildren(true);
    }
    if (qt.arguments().contains(u"--saved-mixed-catalog-children"_s)) {
        return independentCatalogChildren(true, true, true);
    }
    if (qt.arguments().contains(u"--shared-owner-catalog-children"_s)) {
        return independentCatalogChildren(true, false, true);
    }
    if (qt.arguments().contains(u"--many-fallback-providers"_s)) {
        return independentCatalogChildren(true, true, false, OrderedOwnerFixture::ManyProviders);
    }
    if (qt.arguments().contains(u"--computed-include-fallback"_s)) {
        return independentCatalogChildren(true, true, false, OrderedOwnerFixture::ComputedInclude);
    }
    if (qt.arguments().contains(u"--ordered-macro-providers"_s)) {
        return orderedMacroProviderOutline(tools.slang.path);
    }
    if (qt.arguments().contains(u"--ordered-macro-failure"_s)) {
        return orderedMacroProviderOutline(tools.slang.path, MacroFailure::Active);
    }
    if (qt.arguments().contains(u"--ordered-macro-leaf-failure"_s)) {
        return orderedMacroProviderOutline(tools.slang.path, MacroFailure::Leaf);
    }
    if (qt.arguments().contains(u"--stress"_s)) {
        return stressRealtimeEdits();
    }
    QTemporaryDir temp;
    const QString root = temp.filePath(u"project"_s);
    const QString state = temp.filePath(u"state"_s);
    const QString top = root + u"/rtl/top.sv"_s;
    const QString original = root + u"/rtl/original.sv"_s;
    const QString alternate = root + u"/include/alternate.svh"_s;
    const QString alternateOwner = root + u"/lib/alternate.sv"_s;
    const QString macroParent = root + u"/rtl/macro_parent.sv"_s;
    const QString scopedParent = root + u"/rtl/scoped_parent.sv"_s;
    const QString scopedBridge = root + u"/rtl/scoped_bridge.sv"_s;
    const QString variant = root + u"/rtl/variant.sv"_s;
    const QString driver = root + u"/rtl/variant_driver.sv"_s;
    const QString oversized = root + u"/rtl/oversized.sv"_s;
    const QByteArray oversizedName(270, 'x');
    const QString filelist = root + u"/sources.f"_s;
    const QByteArray literalInstance = "  alternate via_literal (.correct(1'b0));\n";
    const QByteArray macroParentText =
        QByteArray("`define KEEP_CHILD alternate via_macro (.macro_bad_port(1'b0));\n"
                   "module macro_parent;\n") + literalInstance
        + "  `KEEP_CHILD\n  genuinely_missing u_missing ();\nendmodule\n";
    const QByteArray topText =
        "module top;\n"
        "  original u_child (.correct(1'b0));\n"
        "  genuinely_missing u_missing ();\n"
        "  `include \"options.svh\"\n"
        "  `ifdef PROJECT_WIDTH\n"
        "    if (`PROJECT_WIDTH == 2) begin : width_two\n"
        "      assign probe = only_width_two;\n"
        "    end else begin : changed_width\n"
        "      assign probe = only_changed_width;\n"
        "    end\n"
        "  `else\n"
        "    assign probe = only_undefined_width;\n"
        "  `endif\n"
        "endmodule\n";
    if (!temp.isValid() || !writeFile(top, topText)
        || !writeFile(original, "module original(input logic correct); endmodule\n")
        || !writeFile(alternate, "`ifdef ENABLE_ALTERNATE\n"
                                 "module alternate(input logic correct); endmodule\n`endif\n")
        || !writeFile(alternateOwner, "`define ENABLE_ALTERNATE\n`include \"alternate.svh\"\n")
        || !writeFile(root + u"/rtl/options.svh"_s, "logic probe;\n")
        || !writeFile(macroParent, macroParentText)
        || !writeFile(scopedParent, "module scoped_top; scoped_bridge u_bridge (); endmodule\n"
                                    "module scoped_sibling;\n"
                                    "  alternate u_child (.sibling_bad_port(1'b0));\n"
                                    "  genuinely_missing u_missing ();\nendmodule\n")
        || !writeFile(scopedBridge, "module scoped_bridge; alternate u_child (.correct(1'b0)); endmodule\n")
        || !writeFile(variant, "module variant #(parameter bit USE_ALTERNATE = 1);\n"
                               "  if (USE_ALTERNATE) begin : use_alternate\n"
                               "    alternate u_child (.variant_bad_port(1'b0));\n"
                               "    genuinely_missing u_missing ();\n"
                               "  end else begin : use_original\n"
                               "    original u_child (.correct(1'b0));\n"
                               "  end\nendmodule\n")
        || !writeFile(driver, "module variant_driver; variant #(.USE_ALTERNATE(0)) u_variant (); endmodule\n")
        || !writeFile(oversized, "module " + oversizedName + ";\n"
                                "  logic visible_signal;\n"
                                "  missing_from_oversized u_missing ();\nendmodule\n")
        || !writeFile(filelist, "rtl/top.sv\nrtl/original.sv\nlib/alternate.sv\nrtl/macro_parent.sv\n"
                              "rtl/scoped_parent.sv\nrtl/scoped_bridge.sv\nrtl/variant.sv\nrtl/variant_driver.sv\n"
                              "rtl/oversized.sv\n+incdir+rtl+include\n")
        || !writeFile(state + u"/settings.toml"_s, "\"tools.lsp_backend\" = \"slang\"\n")) {
        std::puts("FAIL: fixture creation");
        return 1;
    }

    auto editor = vedit::editor::makeEditCoreProvider();
    vedit::app::ShellOptions options;
    options.projectRoot = root;
    options.stateDir = state;
    options.restoreSession = false;
    vedit::app::ApplicationShell shell(options);
    shell.editorArea()->setProvider(editor.get());
    shell.editorArea()->ensurePane();
    workspace::IntegrationOptions integration;
    integration.projectRoot = root;
    integration.stateDir = state;
    workspace::installProject(shell, integration);
    workspace::installModuleTree(shell, integration);
    workspace::installDiagnostics(shell, integration);
    shell.panels()->showPanel(u"outline"_s, &shell);
    shell.resize(1050, 700);
    shell.show();

    auto *model = workspace::projectModelForShell(shell);
    auto *tree = shell.findChild<workspace::module_tree::ModuleTreePanel *>();
    auto *controller = workspace::diagnosticsControllerForShell(shell);
    auto *pane = shell.editorArea()->activePane();
    QString error;
    if (model == nullptr || tree == nullptr || controller == nullptr || pane == nullptr
        || !pane->openFile(top, &error)) {
        std::printf("FAIL: open: %s\n", qPrintable(error));
        return 1;
    }
    auto *view = qobject_cast<KTextEditor::View *>(pane->editorWidget());
    if (view == nullptr) {
        std::puts("FAIL: missing editor view");
        return 1;
    }
    const auto diagnosticsText = [&] {
        QStringList messages;
        for (const auto &row : controller->lowerRowsForFile(top)) {
            messages.append(row.message);
        }
        return messages.join(u'|');
    };
    const auto expectWidth = [&](const char *label, const QString &expected) {
        const bool pass = waitFor([&] {
            const QString rows = diagnosticsText();
            return controller->session().backendName == u"slang"
                && rows.contains(expected) && rows.contains(u"genuinely_missing")
                && (!rows.contains(u"only_width_two") || expected == u"only_width_two")
                && (!rows.contains(u"only_changed_width") || expected == u"only_changed_width")
                && (!rows.contains(u"only_undefined_width") || expected == u"only_undefined_width");
        });
        std::printf("%s pass=%d authored=[%s] resolved=[%s] rows=[%s]\n", label, pass,
                    qPrintable(model->projectDefines().join(u',')), qPrintable(model->defines().join(u',')),
                    qPrintable(diagnosticsText()));
        return pass;
    };
    if (!model->importFilelists({filelist}, &error)) {
        std::printf("FAIL: import: %s\n", qPrintable(error));
        return 1;
    }
    const bool catalogReady = waitFor([&] {
        const auto catalog = tree->catalog();
        const auto *definition = catalog.find(u"alternate"_s);
        return definition != nullptr && QFileInfo(definition->file).canonicalFilePath() == alternate
            && QFileInfo(definition->compilationUnit).canonicalFilePath() == alternateOwner
            && controller->fileSetReport().files.contains(original);
    });
    const auto *outlinePanel = shell.findChild<diagnostics::DiagnosticsPanel *>();
    const bool oversizedAliasIsolated = waitFor([&] {
        return tree->catalog().find(QString::fromLatin1(oversizedName)) != nullptr
            && shell.property("vedit.diagnostics.slangCompilationFiles").toStringList().contains(top)
            && outlinePanel != nullptr && outlinePanel->outlineRowCount() > 0
            && diagnosticsText().contains(u"genuinely_missing");
    });
    std::printf("OVERSIZED-ALIAS-ISOLATED pass=%d outline_rows=%d reason='%s' rows=[%s]\n",
                oversizedAliasIsolated, outlinePanel ? outlinePanel->outlineRowCount() : 0,
                qPrintable(controller->realtimeReason()), qPrintable(diagnosticsText()));
    if (!oversizedAliasIsolated) {
        return 1;
    }
    const bool initial = expectWidth("AFTER-IMPORT", u"only_undefined_width"_s);
    const bool added = addDefine(shell, u"PROJECT_WIDTH=2"_s);
    const bool importedMacro = expectWidth("ADDED", u"only_width_two"_s);
    const bool changed = removeDefine(shell, u"PROJECT_WIDTH=2"_s) && addDefine(shell, u"PROJECT_WIDTH=3"_s);
    const bool changedMacro = expectWidth("REPLACED", u"only_changed_width"_s);
    const bool removed = removeDefine(shell, u"PROJECT_WIDTH=3"_s);
    const bool removedMacro = expectWidth("REMOVED", u"only_undefined_width"_s);

    QString brokenSyntaxTop = QString::fromUtf8(topText);
    brokenSyntaxTop.replace(u"module top;\n"_s, u"module top;\n  assign broken_mid_edit = (\n"_s);
    const quint64 beforeBrokenSyntax = controller->analysisCount();
    view->document()->setText(brokenSyntaxTop);
    const bool dirtySyntaxKeptChild = waitFor([&] {
        const QString rows = diagnosticsText();
        return controller->analysisCount() > beforeBrokenSyntax && controller->analyzeWasDirty()
            && controller->state() != diagnostics::BackendState::Reparsing && !rows.isEmpty()
            && controller->fileSetReport().files.contains(original)
            && !rows.contains(u"unknown module 'original'");
    });
    std::printf("DIRTY-SYNTAX-KEPT-CHILD pass=%d inputs=[%s] rows=[%s]\n", dirtySyntaxKeptChild,
                qPrintable(controller->fileSetReport().files.join(u',')), qPrintable(diagnosticsText()));

    QString edited = QString::fromUtf8(topText);
    edited.replace(u"original u_child"_s, u"alternate u_child"_s);
    edited.replace(u".correct"_s, u".intentional_bad_port"_s);
    view->document()->setText(edited);
    const bool childResolved = waitFor([&] {
        const QString rows = diagnosticsText();
        return rows.contains(u"genuinely_missing") && rows.contains(u"intentional_bad_port")
            && !rows.contains(u"unknown module 'alternate'")
            && controller->fileSetReport().files.contains(alternateOwner)
            && !controller->fileSetReport().files.contains(alternate)
            && !controller->fileSetReport().files.contains(original);
    });
    std::printf("DIRECT-CHILD tree=%d pass=%d inputs=[%s] rows=[%s]\n", catalogReady, childResolved,
                qPrintable(controller->fileSetReport().files.join(u',')), qPrintable(diagnosticsText()));
    const auto knownInstanceResolved = [&] {
        const QString rows = diagnosticsText();
        return rows.contains(u"genuinely_missing") && !rows.contains(u"unknown module 'alternate'")
            && !rows.contains(u"intentional_bad_port") && controller->session().state == diagnostics::BackendState::Ready;
    };
    edited.replace(u".intentional_bad_port"_s, u".correct"_s);
    view->document()->setText(edited);
    const bool corrected = waitFor(knownInstanceResolved);
    QElapsedTimer settle;
    settle.start();
    const bool settled = waitFor([&] { return settle.elapsed() >= 900; }, 1400);
    QFile savedSource(top);
    const bool diskUnchanged = savedSource.open(QIODevice::ReadOnly) && savedSource.readAll() == topText;
    const bool fresh = corrected && settled && knownInstanceResolved() && diskUnchanged;
    std::printf("DIRECT-CHILD-CORRECTED fresh=%d disk-unchanged=%d rows=[%s]\n", fresh, diskUnchanged,
                qPrintable(diagnosticsText()));

    QString ifdefPortEdited = edited;
    ifdefPortEdited.replace(
        u"alternate u_child (.correct(1'b0));"_s,
        u"alternate u_child (\n`ifdef PROJECT_WIDTH\n    .correct(1'b0)\n`else\n    .correct(1'b0)\n`endif\n  );"_s);
    const quint64 beforeIfdefPorts = controller->analysisCount();
    view->document()->setText(ifdefPortEdited);
    const bool ifdefPortsResolved = waitFor([&] {
        return controller->analysisCount() > beforeIfdefPorts && knownInstanceResolved()
            && controller->fileSetReport().files.contains(alternateOwner)
            && !controller->fileSetReport().files.contains(original);
    });
    std::printf("IFDEF-PORTS-CHILD pass=%d inputs=[%s] rows=[%s]\n", ifdefPortsResolved,
                qPrintable(controller->fileSetReport().files.join(u',')), qPrintable(diagnosticsText()));
    const quint64 beforeRestoreEdited = controller->analysisCount();
    view->document()->setText(edited);
    const bool restoredEdited = waitFor([&] {
        return controller->analysisCount() > beforeRestoreEdited && knownInstanceResolved();
    });

    auto *save = shell.commands()->action(u"file.save"_s);
    if (save == nullptr) {
        std::puts("FAIL: missing Save action");
        return 1;
    }
    save->trigger();
    QFile reopenedSource(top);
    const bool saved = reopenedSource.open(QIODevice::ReadOnly) && reopenedSource.readAll() == edited.toUtf8();
    const bool closed = saved && pane->closeTab(pane->activeTabIndex()) && pane->openFile(original, &error)
        && waitFor([&] { return controller->analyzeFileName() == original; });
    const quint64 beforeReopen = controller->analysisCount();
    const bool reopened = closed && pane->closeTab(pane->activeTabIndex()) && pane->openFile(top, &error)
        && waitFor([&] {
            return controller->analysisCount() > beforeReopen && controller->fileSetReport().files.contains(alternateOwner)
                && knownInstanceResolved() && !controller->analyzeWasDirty();
        });
    std::printf("SAVED-REOPEN pass=%d saved=%d inputs=[%s] rows=[%s]\n", reopened, saved,
                qPrintable(controller->fileSetReport().files.join(u',')), qPrintable(diagnosticsText()));

    const auto *moduleTree = tree->findChild<QTreeWidget *>(u"module-tree"_s);
    auto *outline = shell.findChild<QTreeWidget *>(u"diagnosticsIssues"_s);
    const auto outlineRows = [&] {
        QStringList messages;
        if (outline != nullptr) {
            for (QTreeWidgetItemIterator item(outline); *item != nullptr; ++item) {
                if ((*item)->parent() != nullptr) {
                    messages.append((*item)->text(0));
                }
            }
        }
        return messages.join(u'|');
    };
    model->setTop(u"scoped_top"_s);
    const bool scopedTreeReady = waitFor([&] {
        const auto catalog = tree->catalog();
        return catalog.valid && catalog.top == u"scoped_top" && catalog.reachableFiles.contains(scopedParent)
            && moduleTree != nullptr
            && !moduleTree->findItems(u"alternate"_s, Qt::MatchExactly | Qt::MatchRecursive, 1).isEmpty();
    });
    const bool openedScopedParent = pane->closeTab(pane->activeTabIndex()) && pane->openFile(scopedParent, &error);
    const bool siblingResolved = openedScopedParent && waitFor([&] {
        const QString rows = outlineRows();
        return controller->analyzeFileName() == scopedParent && !controller->analyzeWasDirty()
            && controller->fileSetReport().files == QStringList{alternateOwner, scopedBridge, scopedParent}
            && rows.contains(u"sibling_bad_port") && rows.contains(u"genuinely_missing")
            && !rows.contains(u"unknown module 'alternate'");
    });
    std::printf("SCOPED-SIBLING tree=%d pass=%d inputs=[%s] outline=[%s]\n", scopedTreeReady, siblingResolved,
                qPrintable(controller->fileSetReport().files.join(u',')), qPrintable(outlineRows()));
    model->setTop({});
    const bool restoredAuto = waitFor([&] { return tree->catalog().valid && tree->catalog().top.isEmpty(); });
    const bool openedVariant = pane->closeTab(pane->activeTabIndex()) && pane->openFile(variant, &error);
    const bool variantResolved = openedVariant && waitFor([&] {
        const QString rows = outlineRows();
        return controller->analyzeFileName() == variant && !controller->analyzeWasDirty()
            && controller->fileSetReport().files == QStringList{alternateOwner, original, variant}
            && rows.contains(u"variant_bad_port") && rows.contains(u"genuinely_missing")
            && !rows.contains(u"unknown module 'alternate'");
    });
    std::printf("AUTO-VARIANT pass=%d inputs=[%s] outline=[%s]\n", variantResolved,
                qPrintable(controller->fileSetReport().files.join(u',')), qPrintable(outlineRows()));
    const int variantIndex = pane->activeTabIndex();
    auto *variantView = qobject_cast<KTextEditor::View *>(pane->editorWidget());
    bool emptyCleared = false;
    bool oversizedCleared = false;
    bool inactiveEditCleared = false;
    bool inactiveCloseCleared = false;
    const auto variantOwnerInScope = [&] {
        return controller->analyzeFileName() == variant
            && controller->fileSetReport().files.contains(alternateOwner);
    };
    if (openedVariant && variantView != nullptr && variantOwnerInScope() && pane->openFile(original, &error)) {
        const int observerIndex = pane->activeTabIndex();
        auto *document = variantView->document();
        const QString savedVariant = document->text();
        const auto checkUnavailable = [&](const QString &text, QStringView reason) {
            pane->setActiveTab(variantIndex);
            const bool repopulated = waitFor(variantOwnerInScope);
            document->setText(text);
            const bool unavailable = waitFor([&] { return controller->realtimeReason().contains(reason); });
            const auto analyses = controller->analysisCount();
            pane->setActiveTab(observerIndex);
            const bool cleared = waitFor([&] {
                return controller->analysisCount() > analyses && controller->analyzeFileName() == original
                    && !controller->fileSetReport().files.contains(alternateOwner);
            });
            document->setText(savedVariant);
            document->setModified(false);
            return repopulated && unavailable && cleared;
        };
        emptyCleared = checkUnavailable({}, u"editor buffer is empty");
        const QString padding = (u"// "_s + QString(252, u' ') + u'\n')
                                    .repeated(workspace::kActiveFileWatchByteCap / 256 + 1);
        oversizedCleared = checkUnavailable(padding, u"file too large");

        const auto observeVariantOwner = [&] {
            pane->setActiveTab(variantIndex);
            const bool ready = waitFor(variantOwnerInScope);
            pane->setActiveTab(observerIndex);
            return ready && waitFor([&] {
                return controller->analyzeFileName() == original
                    && controller->fileSetReport().files.contains(alternateOwner);
            });
        };
        const auto ownerRemoved = [&] {
            return pane->currentFilePath() == original && controller->analyzeFileName() == original
                && !controller->fileSetReport().files.contains(alternateOwner);
        };
        const bool editSetup = observeVariantOwner();
        document->setText(QString());
        inactiveEditCleared = editSetup && waitFor(ownerRemoved, 2500);
        document->setText(savedVariant);
        document->setModified(false);
        const bool closeSetup = observeVariantOwner();
        const bool closed = pane->closeTab(variantIndex);
        inactiveCloseCleared = closeSetup && closed && waitFor(ownerRemoved, 2500);
    }
    std::printf("INFERRED-SCOPE-INVALIDATION empty=%d oversized=%d inactive-edit=%d inactive-close=%d\n",
                emptyCleared, oversizedCleared, inactiveEditCleared, inactiveCloseCleared);

    const bool openedMacroParent = pane->closeTab(pane->activeTabIndex()) && pane->openFile(macroParent, &error);
    const auto macroRows = [&] {
        QStringList messages;
        for (const auto &row : controller->lowerRowsForFile(macroParent)) {
            messages.append(row.message);
        }
        return messages.join(u'|');
    };
    const bool macroReady = openedMacroParent && waitFor([&] {
        return controller->analyzeFileName() == macroParent && macroRows().contains(u"macro_bad_port")
            && controller->fileSetReport().files == QStringList{alternateOwner, macroParent};
    });
    auto *macroView = qobject_cast<KTextEditor::View *>(pane->editorWidget());
    bool keptMacroOwner = false;
    if (macroReady && macroView != nullptr) {
        QByteArray macroEdit = macroParentText;
        macroEdit.replace(literalInstance, "");
        const quint64 beforeRemoval = controller->analysisCount();
        macroView->document()->setText(QString::fromUtf8(macroEdit));
        keptMacroOwner = waitFor([&] {
            const auto rows = controller->lowerRowsForFile(macroParent);
            const bool freshPort = std::any_of(rows.cbegin(), rows.cend(), [](const auto &row) {
                return row.line == 2 && row.message.contains(u"macro_bad_port");
            });
            return controller->analysisCount() > beforeRemoval && freshPort
                && controller->fileSetReport().files == QStringList{alternateOwner, macroParent}
                && macroRows().contains(u"genuinely_missing") && !macroRows().contains(u"unknown module 'alternate'");
        });
    }
    std::printf("MACRO-CHILD pass=%d before=%d inputs=[%s] rows=[%s]\n", keptMacroOwner, macroReady,
                qPrintable(controller->fileSetReport().files.join(u',')), qPrintable(macroRows()));

    const bool manualOnly = controller->projectPassSerial() == 0 && !controller->projectPassRunning();
    std::printf("PROJECT-MANUAL-ONLY pass=%d\n", manualOnly);
    const bool macroOverride = project_macro_fixture::run(
        shell, *model, *controller, state, writeFile,
        [](auto predicate) { return waitFor(predicate); }, addDefine, removeDefine);

    const QString oversizedFilelist = root + u"/oversized.f"_s;
    const QStringList previousFilelists = model->filelists();
    const bool removedFilelists = std::all_of(previousFilelists.cbegin(), previousFilelists.cend(),
        [&](const QString &entry) { return model->removeFilelist(entry); });
    const bool openedOversized = removedFilelists && writeFile(oversizedFilelist, "rtl/oversized.sv\n")
        && model->importFilelists({oversizedFilelist}, &error) && pane->openFile(oversized, &error);
    const bool allAliasesUnavailable = openedOversized && waitFor([&] {
        const auto rows = controller->lowerRowsForFile(oversized);
        return controller->analyzeFileName() == oversized
            && outlinePanel->statusText().contains(u"The Slang project library could not be prepared")
            && std::any_of(rows.cbegin(), rows.cend(), [](const auto &row) {
                return row.message.contains(u"missing_from_oversized");
            });
    });
    std::printf("ALL-ALIASES-UNAVAILABLE pass=%d status='%s'\n", allAliasesUnavailable,
                qPrintable(outlinePanel->statusText()));
    return initial && added && catalogReady && importedMacro && changed && changedMacro
            && removed && removedMacro && dirtySyntaxKeptChild && childResolved && fresh
            && ifdefPortsResolved && restoredEdited && reopened && scopedTreeReady
            && siblingResolved && restoredAuto && variantResolved && emptyCleared && oversizedCleared
            && inactiveEditCleared && inactiveCloseCleared && keptMacroOwner && manualOnly
            && macroOverride && allAliasesUnavailable ? 0 : 1;
}
