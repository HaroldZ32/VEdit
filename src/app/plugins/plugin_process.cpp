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

PluginProcess::PluginProcess(Output output, Exited exited)
    : output_(std::move(output)), exited_(std::move(exited))
{
    process_.setStandardInputFile(QProcess::nullDevice());
    process_.setProcessChannelMode(QProcess::MergedChannels);
    QObject::connect(&process_, &QProcess::readyReadStandardOutput, &process_, [this] {
        output_(process_.readAllStandardOutput());
    });
    QObject::connect(&process_, &QProcess::started, &process_, [this] {
        if (cancelled_) {
            killGroup();
        }
    });
    QObject::connect(&process_, &QProcess::finished, &process_,
                     [this](int code, QProcess::ExitStatus status) {
        finish(cancelled_ || status != QProcess::NormalExit ? VEDIT_PLUGIN_ERROR : code);
    });
    QObject::connect(&process_, &QProcess::errorOccurred, &process_, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            finish(VEDIT_PLUGIN_ERROR);
        }
    });
}

int32_t PluginProcess::start(const VeditPluginProcessV1 *request)
{
    if (running_ || request == nullptr || request->struct_size < sizeof(*request) ||
        request->program == nullptr || *request->program == '\0' ||
        (request->argc != 0 && request->argv == nullptr) ||
        (request->environment_count != 0 && request->environment == nullptr)) {
        return VEDIT_PLUGIN_ERROR;
    }
    QStringList args;
    for (uint32_t i = 0; i < request->argc; ++i) {
        if (request->argv[i] == nullptr) {
            return VEDIT_PLUGIN_ERROR;
        }
        args.append(QString::fromUtf8(request->argv[i]));
    }
    const QString cwd = QString::fromUtf8(request->working_directory);
    auto environment = hostEnvironment(cwd);
    for (uint32_t i = 0; i < request->environment_count; ++i) {
        const QString entry = QString::fromUtf8(request->environment[i]);
        const qsizetype equals = entry.indexOf(QLatin1Char('='));
        if (equals <= 0) {
            return VEDIT_PLUGIN_ERROR;
        }
        environment.insert(entry.left(equals), entry.mid(equals + 1));
    }
    const QString program = resolveProgram(QString::fromUtf8(request->program), cwd, environment);
    const QString helper = qEnvironmentVariable("VEDIT_PLUGIN_EXEC");
    if (!helper.isEmpty()) {
        const QFileInfo helperFile(helper);
        if (!helperFile.isAbsolute() || !helperFile.isFile() || !helperFile.isExecutable()) {
            output_(QByteArrayLiteral("vedit-plugin-exec: VEdit runtime helper is unavailable\n"));
            exited_(VEDIT_PLUGIN_ERROR);
            return VEDIT_PLUGIN_OK;
        }
        for (const auto &key : environment.keys()) {
            if (key.startsWith(QStringLiteral("LD_"))) {
                environment.remove(key);
            }
        }
        environment.remove(QStringLiteral("LOCPATH"));
        environment.remove(QStringLiteral("GLIBC_TUNABLES"));
        environment.insert(QStringLiteral("VEDIT_PLUGIN_EXEC"), helper);
        args.prepend(program);
        args.prepend(QStringLiteral("--"));
    }
    if (program.isEmpty() || !group_.prepare(process_)) {
        exited_(VEDIT_PLUGIN_ERROR);
        return VEDIT_PLUGIN_OK;
    }
    running_ = true;
    cancelled_ = false;
    process_.setProcessEnvironment(environment);
    process_.setWorkingDirectory(cwd);
    process_.start(helper.isEmpty() ? program : helper, args, QIODevice::ReadOnly);
    return VEDIT_PLUGIN_OK;
}

int32_t PluginProcess::cancel()
{
    if (!running_) {
        return VEDIT_PLUGIN_ERROR;
    }
    cancelled_ = true;
    if (process_.state() == QProcess::Running) {
        killGroup();
    }
    return VEDIT_PLUGIN_OK;
}

void PluginProcess::shutdown()
{
    QObject::disconnect(&process_, nullptr, &process_, nullptr);
    if (process_.state() == QProcess::Starting) {
        process_.waitForStarted(1000);
    }
    if (process_.state() == QProcess::Starting) {
        // The wrapper may not have joined its group yet.
        process_.kill();
    } else if (process_.state() == QProcess::Running) {
        killGroup();
    }
    if (process_.state() != QProcess::NotRunning) {
        process_.waitForFinished(1000);
    }
    group_.release();
    running_ = false;
}

void PluginProcess::killGroup()
{
    if (!group_.signal()) {
        process_.kill();
    }
}

void PluginProcess::finish(int32_t status)
{
    group_.release();
    output_(process_.readAllStandardOutput());
    running_ = false;
    exited_(status);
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
