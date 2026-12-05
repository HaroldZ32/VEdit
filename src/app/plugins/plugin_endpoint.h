#pragma once

#include "package_manifest.h"
#include "plugin_process_group.h"
#include "plugin_services.h"

#include <QHash>
#include <QProcess>
#include <QSocketNotifier>
#include <QTimer>

namespace vedit::app {

class PluginEndpoint final : public QObject {
public:
    using Dispatch = std::function<void(const QString &, const QJsonObject &,
                                       plugins::PluginServices::Reply, plugins::PluginServices::Reject)>;
    struct Callbacks {
        Dispatch dispatch;
        std::function<void()> ready;
        std::function<void(const QString &)> closed;
        std::function<void()> finished;
    };

    PluginEndpoint(plugins::PluginManifest manifest, Callbacks callbacks, QObject *parent);
    ~PluginEndpoint() override;
    void start();
    void stop();
    void notify(const QString &method, const QJsonObject &params);

private:
    enum class Phase { Starting, Active, Stopping, Closed };

    bool openOutput();
    void closeOutput();
    void readOutput();
    void drainOutput();
    void readDiagnostics();
    void receiveFrame(const QByteArray &payload);
    void receiveRequest(const QJsonObject &message);
    void receiveResponse(const QJsonObject &message);
    void complete(const QByteArray &key, quint64 serial, const QJsonValue &id,
                  const QJsonValue &result, int code = 0, const QString &error = {});
    void send(QJsonObject object);
    void sendError(const QJsonValue &id, int code, const QString &message);
    void fail(const QString &reason);
    void killProcess();
    void processFinished();

    plugins::PluginManifest manifest_;
    Callbacks callbacks_;
    QProcess process_;
    PluginProcessGroup group_;
    QTimer deadline_;
    QSocketNotifier stdoutNotifier_{QSocketNotifier::Read};
    QByteArray output_;
    QByteArray diagnostics_;
    QHash<QByteArray, quint64> requests_;
    quint64 requestSerial_ = 0;
    qsizetype pendingIdBytes_ = 0;
    qsizetype outputBegin_ = 0;
    qsizetype scanFrom_ = 0;
    Phase phase_ = Phase::Starting;
    int stdoutRead_ = -1;
    int stdoutWrite_ = -1;
    bool drainingOutput_ = false;
    bool drainQueued_ = false;
    bool finished_ = false;
    bool termSent_ = false;
    bool initializeSent_ = false;
};

} // namespace vedit::app
