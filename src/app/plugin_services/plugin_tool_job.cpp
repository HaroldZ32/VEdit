#include "plugin_tool_job.h"

#include "plugins/plugin_process.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QJsonArray>

#include <algorithm>
#include <utility>

namespace vedit::plugins {

PluginToolJob::PluginToolJob(Output output, Exited exited)
    : QObject(QCoreApplication::instance()), output_(std::move(output)), exited_(std::move(exited))
{
    process_.setStandardInputFile(QProcess::nullDevice());
    connect(&process_, &QProcess::readyReadStandardOutput, this, [this] { drain(QProcess::StandardOutput); });
    connect(&process_, &QProcess::readyReadStandardError, this, [this] { drain(QProcess::StandardError); });
    connect(&process_, &QProcess::started, this, [this] {
        if (cancelled_) {
            killGroup();
        }
    });
    connect(&process_, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        if (cancelled_) {
            finish(QStringLiteral("cancelled"));
        } else if (status == QProcess::CrashExit) {
            finish(QStringLiteral("crashed"));
        } else {
            finish(QStringLiteral("exited"), code);
        }
    });
    connect(&process_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart) {
            return;
        }
        if (const Output output = output_; !cancelled_ && output) {
            output(QStringLiteral("stderr"), process_.errorString() + QLatin1Char('\n'));
        }
        finish(cancelled_ ? QStringLiteral("cancelled") : QStringLiteral("failed"));
    });
}

bool PluginToolJob::prepare(const QJsonObject &params, const QString &defaultCwd, QString *error)
{
    const QString cwd = params.value(QStringLiteral("cwd")).toString(defaultCwd);
    if (!QFileInfo(cwd).isDir()) {
        *error = QStringLiteral("Tool working directory does not exist");
        return false;
    }
    QStringList args;
    const auto arguments = params.value(QStringLiteral("args")).toArray();
    for (const auto arg : arguments) {
        args.append(arg.toString());
    }
    if (!app::preparePluginProcess(process_, params.value(QStringLiteral("program")).toString(),
                                   cwd, std::move(args), params.value(QStringLiteral("env")).toObject(), error)) {
        return false;
    }
    if (!group_.prepare(process_)) {
        *error = QStringLiteral("Could not prepare the tool process group");
        return false;
    }
    return true;
}

void PluginToolJob::start()
{
    if (!finished_) {
        if (cancelled_) {
            finish(QStringLiteral("cancelled"));
        } else {
            process_.start();
        }
    }
}

void PluginToolJob::cancel()
{
    cancelled_ = true;
    if (process_.state() == QProcess::Running) {
        killGroup();
    }
}

void PluginToolJob::abandon()
{
    output_ = {};
    exited_ = {};
    cancelled_ = true;
    if (process_.state() == QProcess::NotRunning) {
        group_.release();
        deleteLater();
    } else {
        killGroup();
    }
}

void PluginToolJob::drain(QProcess::ProcessChannel channel)
{
    const bool stdoutChannel = channel == QProcess::StandardOutput;
    const QByteArray bytes = stdoutChannel ? process_.readAllStandardOutput() : process_.readAllStandardError();
    const QString stream = stdoutChannel ? QStringLiteral("stdout") : QStringLiteral("stderr");
    auto &decoder = stdoutChannel ? stdoutDecoder_ : stderrDecoder_;
    constexpr qsizetype chunkSize = 16 * 1024;
    for (qsizetype offset = 0; offset < bytes.size() && output_; offset += chunkSize) {
        const QByteArrayView chunk(bytes.constData() + offset, std::min(chunkSize, bytes.size() - offset));
        const QString text = decoder(chunk);
        if (!text.isEmpty()) {
            const Output output = output_;
            output(stream, text);
        }
    }
}

void PluginToolJob::finish(const QString &status, const QJsonValue &exitCode)
{
    if (finished_) {
        return;
    }
    finished_ = true;
    group_.release();
    drain(QProcess::StandardOutput);
    drain(QProcess::StandardError);
    if (const Exited exited = exited_) {
        exited(status, exitCode);
    }
    deleteLater();
}

void PluginToolJob::killGroup()
{
    group_.signal();
    process_.kill();
}

} // namespace vedit::plugins
