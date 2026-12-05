#include "plugin_process.h"

#include "app_shell.h"
#include "panel_registry.h"
#include "terminal_panel.h"
#include "terminal_widget.h"
#include "vd_ffi.h"

#include <QDir>
#include <QDockWidget>
#include <QFile>
#include <QFileInfo>
#include <QStatusBar>

#include <utility>

namespace vedit::app {
namespace {

QProcessEnvironment hostEnvironment(const QString &directory)
{
    QProcessEnvironment environment;
    const QByteArray cwd = QFile::encodeName(directory);
    // This ABI returns the product's effective host environment. It resolves
    // a shell path as part of the plan, but does not execute the shell.
    char *shell = nullptr;
    VdEnvSnapshot snapshot{};
    const bool captured = vd_host_terminal_plan("/bin/sh", cwd.constData(), &shell, &snapshot) == 1;
    vd_string_free(shell);
    if (!captured) {
        return QProcessEnvironment::systemEnvironment();
    }
    for (size_t i = 0; i < snapshot.count; ++i) {
        const auto &item = snapshot.items[i];
        environment.insert(QString::fromLocal8Bit(item.name), QString::fromLocal8Bit(item.value));
    }
    vd_env_snapshot_free(&snapshot);
    return environment;
}

QString resolveProgram(const QString &program, const QString &cwd, const QProcessEnvironment &env)
{
    if (program.contains(QLatin1Char('/'))) {
        return QDir(cwd).absoluteFilePath(program);
    }
    for (const QString &path : env.value(QStringLiteral("PATH")).split(QLatin1Char(':'))) {
        const QDir directory(QDir(cwd).absoluteFilePath(path));
        const QFileInfo candidate(directory.filePath(program));
        if (candidate.isFile() && candidate.isExecutable()) {
            return candidate.absoluteFilePath();
        }
    }
    return {};
}

} // namespace

bool preparePluginProcess(QProcess &process, const QString &program, const QString &cwd,
                          QStringList args, const QJsonObject &overrides, QString *error)
{
    auto environment = hostEnvironment(cwd);
    for (auto variable = overrides.constBegin(); variable != overrides.constEnd(); ++variable) {
        environment.insert(variable.key(), variable.value().toString());
    }
    const auto executable = resolveProgram(program, cwd, environment);
    const QFileInfo file(executable);
    if (!file.isFile() || !file.isExecutable()) {
        *error = QStringLiteral("program unavailable or not executable");
        return false;
    }
    const auto helper = qEnvironmentVariable("VEDIT_PLUGIN_EXEC");
    if (!helper.isEmpty()) {
        const QFileInfo helperFile(helper);
        if (!helperFile.isAbsolute() || !helperFile.isFile() || !helperFile.isExecutable()) {
            *error = QStringLiteral("VEdit private runtime launcher is unavailable");
            return false;
        }
        for (const auto &key : environment.keys()) {
            if (key.startsWith(QStringLiteral("LD_"))) {
                environment.remove(key);
            }
        }
        environment.remove(QStringLiteral("LOCPATH"));
        environment.remove(QStringLiteral("GLIBC_TUNABLES"));
        environment.insert(QStringLiteral("VEDIT_PLUGIN_EXEC"), helper);
        args.prepend(executable);
        args.prepend(QStringLiteral("--"));
    }
    process.setProgram(helper.isEmpty() ? executable : helper);
    process.setArguments(std::move(args));
    process.setWorkingDirectory(cwd);
    process.setProcessEnvironment(environment);
    return true;
}

void appendPluginOutput(ApplicationShell &shell, const QByteArray &bytes, char &previousByte)
{
    if (bytes.isEmpty()) {
        return;
    }
    const QString terminalId = QStringLiteral("terminal");
    if (!shell.panels()->isVisible(terminalId)) {
        shell.panels()->showPanel(terminalId, &shell);
    }
    auto *dock = shell.panels()->dock(terminalId);
    auto *panel = dock ? qobject_cast<vedit::terminal::TerminalPanel *>(dock->widget()) : nullptr;
    auto *terminal = panel ? panel->terminal() : nullptr;
    if (!terminal) {
        shell.statusBar()->showMessage(QString::fromUtf8(bytes).trimmed(), 8000);
        return;
    }
    QByteArray normalised;
    normalised.reserve(bytes.size());
    for (const char byte : bytes) {
        if (byte == '\n' && previousByte != '\r') {
            normalised.append('\r');
        }
        normalised.append(byte);
        previousByte = byte;
    }
    terminal->screen().feed(normalised.constData(), static_cast<size_t>(normalised.size()));
    terminal->scrollToBottom();
    terminal->update();
}

} // namespace vedit::app
