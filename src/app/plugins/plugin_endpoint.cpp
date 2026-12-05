#include "plugin_endpoint.h"

#include "plugin_process.h"
#include "plugin_wire.h"

#include <QPointer>
#include <QScopeGuard>

#include <array>
#include <cerrno>
#include <fcntl.h>
#include <unistd.h>
#include <utility>

namespace vedit::app {
namespace wire = plugins::wire;
namespace {

void closeFd(int &fd)
{
    if (fd >= 0) {
        ::close(std::exchange(fd, -1));
    }
}

} // namespace

PluginEndpoint::PluginEndpoint(plugins::PluginManifest manifest, Callbacks callbacks, QObject *parent)
    : QObject(parent), manifest_(std::move(manifest)), callbacks_(std::move(callbacks))
{
    process_.setProcessChannelMode(QProcess::SeparateChannels);
    process_.setStandardOutputFile(QProcess::nullDevice());
    connect(&stdoutNotifier_, &QSocketNotifier::activated, this, [this] { readOutput(); });
    deadline_.setSingleShot(true);
    connect(&deadline_, &QTimer::timeout, this, [this] {
        if (phase_ == Phase::Starting) {
            fail(QStringLiteral("initialize deadline exceeded"));
        } else if (phase_ == Phase::Stopping && !termSent_) {
            termSent_ = true;
            if (!group_.terminate()) {
                process_.terminate();
            }
            deadline_.start(wire::limit(u"terminateGraceMilliseconds"));
        } else {
            killProcess();
        }
    });
    connect(&process_, &QProcess::started, this, [this] {
        closeFd(stdoutWrite_);
        if (phase_ != Phase::Starting) {
            killProcess();
            return;
        }
        initializeSent_ = true;
        send({{"id", 1}, {"method", "initialize"}, {"params", QJsonObject{
            {"protocolVersion", wire::catalog().value("protocolVersion")},
            {"pluginId", manifest_.id}, {"pluginRoot", manifest_.root}}}});
        if (phase_ != Phase::Closed) {
            stdoutNotifier_.setEnabled(true);
        }
    });
    connect(&process_, &QProcess::readyReadStandardError, this, [this] { readDiagnostics(); });
    connect(&process_, &QProcess::finished, this, [this](int, QProcess::ExitStatus status) {
        if (phase_ == Phase::Starting || phase_ == Phase::Active) {
            fail(output_.size() > outputBegin_ ? QStringLiteral("truncated stdout frame at exit") :
                 status == QProcess::CrashExit ? QStringLiteral("endpoint crashed") :
                                                 QStringLiteral("endpoint exited"));
        }
        processFinished();
    });
    connect(&process_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart || error == QProcess::ReadError || error == QProcess::WriteError) {
            fail(QStringLiteral("endpoint I/O failure: %1").arg(process_.errorString()));
        }
    });
}

PluginEndpoint::~PluginEndpoint()
{
    process_.disconnect(this);
    closeOutput();
    if (process_.state() != QProcess::NotRunning) {
        killProcess();
    }
}

void PluginEndpoint::start()
{
    if (phase_ != Phase::Starting) {
        return;
    }
    const auto executable = plugins::pluginExecutable(manifest_.root, manifest_.entrypoint);
    if (executable.isEmpty()) {
        fail(QStringLiteral("entrypoint unavailable or outside plugin directory"));
        return;
    }
    QString error;
    if (!preparePluginProcess(process_, executable, manifest_.root, {}, {}, &error)) {
        fail(error);
        return;
    }
    if (!openOutput()) {
        fail(QStringLiteral("cannot open endpoint stdout channel"));
        return;
    }
    if (!group_.prepare(process_, stdoutWrite_)) {
        fail(QStringLiteral("cannot create endpoint process group"));
        return;
    }
    deadline_.start(wire::limit(u"initializeMilliseconds"));
    process_.start();
}

void PluginEndpoint::stop()
{
    if (phase_ == Phase::Starting) {
        fail({});
    } else if (phase_ == Phase::Active) {
        phase_ = Phase::Stopping;
        requests_.clear();
        pendingIdBytes_ = 0;
        deadline_.start(wire::limit(u"shutdownGraceMilliseconds"));
        callbacks_.closed({});
        send({{"id", 2}, {"method", "shutdown"}, {"params", QJsonObject{}}});
    }
}

void PluginEndpoint::fail(const QString &reason)
{
    if (phase_ == Phase::Closed) {
        return;
    }
    const bool wasStopping = phase_ == Phase::Stopping;
    phase_ = Phase::Closed;
    deadline_.stop();
    closeOutput();
    requests_.clear();
    pendingIdBytes_ = 0;
    if (!wasStopping) {
        callbacks_.closed(reason);
    }
    killProcess();
    if (process_.state() == QProcess::NotRunning) {
        processFinished();
    }
}

void PluginEndpoint::killProcess()
{
    group_.signal();
    if (process_.state() != QProcess::NotRunning) {
        process_.kill();
    }
}

void PluginEndpoint::processFinished()
{
    if (finished_) {
        return;
    }
    finished_ = true;
    phase_ = Phase::Closed;
    deadline_.stop();
    group_.release();
    closeOutput();
    readDiagnostics();
    if (!diagnostics_.isEmpty()) {
        qDebug("PLUGIN stderr id=%s %s", qPrintable(manifest_.id), diagnostics_.constData());
    }
    if (!drainingOutput_) {
        callbacks_.finished();
    }
}

void PluginEndpoint::readDiagnostics()
{
    const auto bytes = process_.readAllStandardError();
    const auto remaining = wire::limit(u"diagnosticBytes") - diagnostics_.size();
    if (remaining <= 0) {
        return;
    }
    for (char byte : QByteArrayView(bytes).first(qMin(remaining, bytes.size()))) {
        diagnostics_.append(byte >= ' ' && byte <= '~' ? byte : ' ');
    }
}

bool PluginEndpoint::openOutput()
{
    int pipe[2];
    if (::pipe2(pipe, O_CLOEXEC) != 0) {
        return false;
    }
    for (int &fd : pipe) {
        if (fd <= STDERR_FILENO) {
            const auto replacement = ::fcntl(fd, F_DUPFD_CLOEXEC, STDERR_FILENO + 1);
            closeFd(fd);
            fd = replacement;
        }
    }
    stdoutRead_ = pipe[0];
    stdoutWrite_ = pipe[1];
    if (stdoutWrite_ < 0 || ::fcntl(stdoutRead_, F_SETFL, O_NONBLOCK) != 0) {
        closeOutput();
        return false;
    }
    stdoutNotifier_.setSocket(stdoutRead_);
    stdoutNotifier_.setEnabled(false);
    return true;
}

void PluginEndpoint::closeOutput()
{
    stdoutNotifier_.setEnabled(false);
    closeFd(stdoutRead_);
    closeFd(stdoutWrite_);
}

void PluginEndpoint::readOutput()
{
    std::array<char, 64 * 1024> chunk;
    const auto count = ::read(stdoutRead_, chunk.data(), chunk.size());
    if (count < 0 && (errno == EINTR || errno == EAGAIN)) {
        return;
    }
    if (count <= 0) {
        closeOutput();
        if (phase_ == Phase::Starting || phase_ == Phase::Active) {
            fail(count < 0 ? QStringLiteral("stdout read failed") :
                 output_.size() == outputBegin_ ? QStringLiteral("stdout closed") :
                                                  QStringLiteral("truncated stdout frame"));
        }
        return;
    }
    if (output_.size() - outputBegin_ + count > wire::limit(u"outgoingBytes")) {
        fail(QStringLiteral("stdout backlog exceeded limit"));
        return;
    }
    if (outputBegin_ >= static_cast<qsizetype>(chunk.size()) || outputBegin_ == output_.size()) {
        output_.remove(0, outputBegin_);
        scanFrom_ -= outputBegin_;
        outputBegin_ = 0;
    }
    output_.append(chunk.data(), count);
    if (!drainingOutput_ && !drainQueued_) {
        drainOutput();
    }
}

void PluginEndpoint::drainOutput()
{
    const QPointer<PluginEndpoint> session(this);
    drainingOutput_ = true;
    // A service can pump a nested Qt loop. Close its session and discard replies
    // immediately, but defer retirement until the outer dispatch has unwound.
    const auto afterDrain = qScopeGuard([session] {
        if (session) {
            session->drainingOutput_ = false;
            if (session->finished_) {
                session->callbacks_.finished();
            }
        }
    });
    constexpr int framesPerTurn = 64;
    const auto frameLimit = wire::limit(u"frameBytes");
    for (int i = 0; i < framesPerTurn && phase_ != Phase::Closed; ++i) {
        const auto lf = output_.indexOf('\n', scanFrom_);
        const auto end = lf < 0 ? output_.size() : lf;
        if (end - outputBegin_ > frameLimit) {
            fail(QStringLiteral("stdout frame exceeded limit"));
            return;
        }
        if (lf < 0) {
            scanFrom_ = end;
            return;
        }
        const auto frame = output_.mid(outputBegin_, end - outputBegin_);
        outputBegin_ = lf + 1;
        scanFrom_ = outputBegin_;
        receiveFrame(frame);
        if (!session) {
            return;
        }
    }
    if (phase_ != Phase::Closed && outputBegin_ < output_.size()) {
        drainQueued_ = true;
        QTimer::singleShot(0, this, [this] {
            drainQueued_ = false;
            if (phase_ != Phase::Closed) {
                drainOutput();
            }
        });
    }
}

} // namespace vedit::app
