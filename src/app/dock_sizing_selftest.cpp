// Regression test for:
//   1. Filelist -v/-y expansion through ProjectPanel/ProjectModel + shell properties;
//   2. Compact left-dock minimum widths (file-tree, project, vcs) so side panels
//      can be dragged narrow instead of occupying a large fraction of the screen;
//   3. Compact bottom-dock + ApplicationShell minimum heights so >= 1.25x UI
//      scaling on 1080p displays (864 px at 1.25x, 720 px at 1.5x, 540 px at
//      2.0x) can maximize/fullscreen cleanly with a bottom dock open.

#include "app_shell.h"
#include "panel_registry.h"
#include "project/project_integration.h"
#include "project/project_model.h"
#include "project/project_panel.h"
#include "terminal_panel.h"
#include "integration.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QDockWidget>
#include <QElapsedTimer>
#include <QFile>
#include <QGuiApplication>
#include <QLayout>
#include <QScreen>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <QThread>

#include <cstdio>
#include <functional>
#include <memory>

namespace {

int g_checks = 0;
int g_failures = 0;

void check(const char *name, bool ok, const QString &detail = QString())
{
    ++g_checks;
    if (!ok) {
        ++g_failures;
    }
    std::printf("%s %s%s\n", ok ? "PASS" : "FAIL", name,
                detail.isEmpty() ? "" : (" -- " + detail.toStdString()).c_str());
    std::fflush(stdout);
}

void pump(int ms = 80)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < ms) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        QThread::msleep(5);
    }
}

bool waitUntil(const std::function<bool()> &predicate, int timeoutMs = 10000)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < timeoutMs) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        if (predicate()) {
            return true;
        }
        QThread::msleep(10);
    }
    return predicate();
}

void writeFile(const QString &path, const QByteArray &content)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        file.write(content);
    }
}

QSize effectiveMinSize(const QWidget *widget)
{
    if (widget == nullptr) {
        return {};
    }
    QSize result = widget->minimumSizeHint();
    if (widget->layout() != nullptr) {
        result = result.expandedTo(widget->layout()->totalMinimumSize());
    }
    result = result.expandedTo(widget->minimumSize());
    return result;
}

} // namespace

int main(int argc, char **argv)
{
    QApplication app(argc, argv);

    bool verifyFullscreen = false;
    for (int i = 1; i < argc; ++i) {
        if (QString::fromLocal8Bit(argv[i]) == QStringLiteral("--verify-fullscreen")) {
            verifyFullscreen = true;
        }
    }

    QTemporaryDir temp;
    if (!temp.isValid()) {
        std::printf("FAIL tempdir\n");
        return 1;
    }

    const QString stateDir = temp.path() + QStringLiteral("/state");
    const QString projectRoot =
        temp.path() + QStringLiteral("/a_very_long_verilog_project_directory_name_for_dock_width_check");
    writeFile(projectRoot + QStringLiteral("/rtl/top.sv"),
              "module top(input logic clk, output logic q);\n"
              "  cell_v u0(.a(clk), .y(q));\n"
              "endmodule\n");
    writeFile(projectRoot + QStringLiteral("/libs/stdcells.v"),
              "module cell_v(input logic a, output logic y);\n"
              "  assign y = a;\n"
              "endmodule\n"
              "module unused_v(input logic a, output logic y);\n"
              "  assign y = ~a;\n"
              "endmodule\n");
    writeFile(projectRoot + QStringLiteral("/lib_dir/y_mod.sv"),
              "module y_mod(input logic a, output logic y);\n"
              "  assign y = a;\n"
              "endmodule\n");
    writeFile(projectRoot + QStringLiteral("/proj.f"),
              "rtl/top.sv\n-v libs/stdcells.v\n-y lib_dir\n");

    vedit::app::ShellOptions options;
    options.stateDir = stateDir;
    options.projectRoot = projectRoot;
    options.restoreSession = false;
    options.showDefaultPanels = true;
    options.deferSessionRestore = true;

    vedit::app::ApplicationShell shell(options);
    vedit::workspace::installPanels(shell, {projectRoot, stateDir, true});
    shell.panels()->setFactory(QStringLiteral("terminal"),
                               vedit::terminal::terminalPanelFactory());
    shell.startSession();
    shell.show();
    pump(150);

    // --- 1. Filelist -v / -y wiring through ProjectModel, ProjectPanel, shell properties ---
    auto *projectPanel = shell.findChild<vedit::workspace::project::ProjectPanel *>();
    auto *projectModel = vedit::workspace::projectModelForShell(shell);
    check("vy.project-panel-present", projectPanel != nullptr && projectModel != nullptr);
    if (projectPanel != nullptr && projectModel != nullptr) {
        projectPanel->setInteractiveDialogs(false);
        const bool imported = projectPanel->importFilelists({projectRoot + QStringLiteral("/proj.f")});
        check("vy.import-accepted", imported);
        const bool expanded = waitUntil([projectModel]() {
            return !projectModel->isPending() && !projectModel->files().isEmpty();
        });
        check("vy.expansion-finished", expanded);
        check("vy.primary-files-separate",
              projectModel->files().size() == 1
                  && projectModel->files().first().endsWith(QStringLiteral("rtl/top.sv")),
              projectModel->files().join(QStringLiteral(", ")));
        check("vy.lib-files-populated",
              projectModel->libFiles().size() == 1
                  && projectModel->libFiles().first().endsWith(QStringLiteral("libs/stdcells.v")),
              projectModel->libFiles().join(QStringLiteral(", ")));
        check("vy.lib-dirs-populated",
              projectModel->libDirs().size() == 1
                  && projectModel->libDirs().first().endsWith(QStringLiteral("lib_dir")),
              projectModel->libDirs().join(QStringLiteral(", ")));
        check("vy.panel-displays-lib-files",
              projectPanel->displayedLibFiles().size() == 1,
              projectPanel->displayedLibFiles().join(QStringLiteral(", ")));
        check("vy.panel-displays-lib-dirs",
              projectPanel->displayedLibDirs().size() == 1,
              projectPanel->displayedLibDirs().join(QStringLiteral(", ")));
        check("vy.shell-publishes-lib-files",
              shell.property("vedit.project.libFiles").toStringList().size() == 1);
        check("vy.shell-publishes-lib-dirs",
              shell.property("vedit.project.libDirs").toStringList().size() == 1);
    }

    // --- 2. Left dock minimum widths ---
    auto *fileTreeDock = shell.panels()->dock(QStringLiteral("file-tree"));
    auto *projectDock = shell.findChild<QDockWidget *>(QStringLiteral("dock-project"));
    check("left.docks-present", fileTreeDock != nullptr && projectDock != nullptr);
    if (fileTreeDock != nullptr && projectDock != nullptr) {
        projectDock->show();
        pump(120);
        const QSize ftMin = effectiveMinSize(fileTreeDock);
        const QSize projMin = effectiveMinSize(projectDock);
        std::printf("INFO dock-file-tree min=%dx%d actual=%dx%d\n",
                    ftMin.width(), ftMin.height(), fileTreeDock->width(), fileTreeDock->height());
        std::printf("INFO dock-project min=%dx%d actual=%dx%d\n",
                    projMin.width(), projMin.height(), projectDock->width(), projectDock->height());
        check("left.file-tree-min-width-compact", ftMin.width() <= 150,
              QStringLiteral("min=%1x%2").arg(ftMin.width()).arg(ftMin.height()));
        check("left.project-min-width-compact", projMin.width() <= 150,
              QStringLiteral("min=%1x%2").arg(projMin.width()).arg(projMin.height()));
        check("left.project-min-height-compact", projMin.height() <= 150,
              QStringLiteral("min=%1x%2").arg(projMin.width()).arg(projMin.height()));

        shell.resizeDocks({fileTreeDock, projectDock}, {150, 150}, Qt::Horizontal);
        pump(100);
        check("left.resizable-narrow",
              fileTreeDock->width() <= 165 && projectDock->width() <= 165,
              QStringLiteral("ft=%1 proj=%2").arg(fileTreeDock->width()).arg(projectDock->width()));
    }

    // --- 3. Bottom docks and shell minimum height for >= 1.25x scaling ---
    auto checkShellHeight = [&shell](const char *label, int maxAllowed) {
        pump(100);
        const QSize shellMin = effectiveMinSize(&shell);
        std::printf("INFO shell(%s) min=%dx%d actual=%dx%d\n",
                    label, shellMin.width(), shellMin.height(), shell.width(), shell.height());
        if (shellMin.height() > maxAllowed) {
            const QSize centralMin = effectiveMinSize(shell.centralWidget());
            std::printf("  DIAG central min=%dx%d\n", centralMin.width(), centralMin.height());
            for (QDockWidget *dock : shell.findChildren<QDockWidget *>()) {
                if (dock != nullptr && dock->isVisible()) {
                    const QSize dMin = effectiveMinSize(dock);
                    const QSize wMin = effectiveMinSize(dock->widget());
                    std::printf("  DIAG dock=%s area=%d min=%dx%d widgetMin=%dx%d actual=%dx%d\n",
                                qPrintable(dock->objectName()),
                                static_cast<int>(shell.dockWidgetArea(dock)),
                                dMin.width(), dMin.height(), wMin.width(), wMin.height(),
                                dock->width(), dock->height());
                }
            }
        }
        check(label, shellMin.height() <= maxAllowed,
              QStringLiteral("minHeight=%1 maxAllowed=%2").arg(shellMin.height()).arg(maxAllowed));
    };

    // (a) Project Lint at bottom (default layout + project open)
    if (auto *lintDock = shell.projectLintDock()) {
        lintDock->show();
    }
    checkShellHeight("bottom.shell-min-height-project-lint", 490);

    // (b) Search at bottom
    if (auto *lintDock = shell.projectLintDock()) {
        lintDock->hide();
    }
    shell.panels()->showPanel(QStringLiteral("search"), &shell);
    if (auto *searchDock = shell.panels()->dock(QStringLiteral("search"))) {
        const QSize sMin = effectiveMinSize(searchDock);
        std::printf("INFO dock-search min=%dx%d\n", sMin.width(), sMin.height());
        check("bottom.search-min-width-compact", sMin.width() <= 170,
              QStringLiteral("min=%1x%2").arg(sMin.width()).arg(sMin.height()));
    }
    checkShellHeight("bottom.shell-min-height-search", 490);
    shell.panels()->hidePanel(QStringLiteral("search"));

    // (c) Terminal at bottom
    shell.panels()->showPanel(QStringLiteral("terminal"), &shell);
    if (auto *termDock = shell.panels()->dock(QStringLiteral("terminal"))) {
        const QSize tMin = effectiveMinSize(termDock);
        std::printf("INFO dock-terminal min=%dx%d\n", tMin.width(), tMin.height());
        check("bottom.terminal-min-height-compact", tMin.height() <= 140,
              QStringLiteral("min=%1x%2").arg(tMin.width()).arg(tMin.height()));
    }
    checkShellHeight("bottom.shell-min-height-terminal", 490);
    shell.panels()->hidePanel(QStringLiteral("terminal"));

    // (d) VCS on left + Project Lint at bottom
    if (auto *lintDock = shell.projectLintDock()) {
        lintDock->show();
    }
    shell.panels()->showPanel(QStringLiteral("vcs"), &shell);
    if (auto *vcsDock = shell.panels()->dock(QStringLiteral("vcs"))) {
        pump(100);
        const QSize vMin = effectiveMinSize(vcsDock);
        std::printf("INFO dock-vcs min=%dx%d actual=%dx%d\n",
                    vMin.width(), vMin.height(), vcsDock->width(), vcsDock->height());
        check("left.vcs-min-width-compact", vMin.width() <= 160,
              QStringLiteral("min=%1x%2").arg(vMin.width()).arg(vMin.height()));
        check("left.vcs-min-height-compact", vMin.height() <= 165,
              QStringLiteral("min=%1x%2").arg(vMin.width()).arg(vMin.height()));
    }
    checkShellHeight("bottom.shell-min-height-with-vcs-and-lint", 640);
    shell.panels()->hidePanel(QStringLiteral("vcs"));

    // (e) Real display fullscreen / maximize verification (when run under Xvfb)
    if (verifyFullscreen) {
        const QScreen *screen = QGuiApplication::primaryScreen();
        check("fullscreen.screen-available", screen != nullptr);
        if (screen != nullptr) {
            const QRect geom = screen->geometry();
            const QSize shellMin = effectiveMinSize(&shell);
            std::printf("INFO screen=%dx%d dpr=%.2f shellMin=%dx%d\n",
                        geom.width(), geom.height(), screen->devicePixelRatio(),
                        shellMin.width(), shellMin.height());
            check("fullscreen.min-fits-screen",
                  shellMin.width() <= geom.width() && shellMin.height() <= geom.height(),
                  QStringLiteral("min=%1x%2 screen=%3x%4")
                      .arg(shellMin.width())
                      .arg(shellMin.height())
                      .arg(geom.width())
                      .arg(geom.height()));
            shell.showFullScreen();
            pump(250);
            std::printf("INFO fullscreen geom=%dx%d isFullScreen=%d\n",
                        shell.width(), shell.height(), shell.isFullScreen());
            check("fullscreen.geometry-fits",
                  shell.width() <= geom.width() && shell.height() <= geom.height(),
                  QStringLiteral("actual=%1x%2 screen=%3x%4")
                      .arg(shell.width())
                      .arg(shell.height())
                      .arg(geom.width())
                      .arg(geom.height()));
        }
    }

    std::printf("%s: %d check(s), %d failure(s)\n", g_failures == 0 ? "PASS" : "FAIL", g_checks,
                g_failures);
    return g_failures == 0 ? 0 : 1;
}
