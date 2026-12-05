#pragma once

#include "plugins/plugin_process_group.h"

#include <QJsonObject>
#include <QProcess>
#include <QStringDecoder>

#include <functional>

namespace vedit::plugins {

class PluginToolJob final : public QObject {
public:
    using Output = std::function<void(const QString &, const QString &)>;
    using Exited = std::function<void(const QString &, const QJsonValue &)>;

    PluginToolJob(Output output, Exited exited);
    bool prepare(const QJsonObject &params, const QString &defaultCwd, QString *error);
    void start();
    void cancel();
    void abandon();

private:
    void drain(QProcess::ProcessChannel channel);
    void finish(const QString &status, const QJsonValue &exitCode = QJsonValue::Null);
    void killGroup();

    QProcess process_;
    app::PluginProcessGroup group_;
    Output output_;
    Exited exited_;
    QStringDecoder stdoutDecoder_{QStringDecoder::Utf8};
    QStringDecoder stderrDecoder_{QStringDecoder::Utf8};
    bool cancelled_ = false;
    bool finished_ = false;
};

} // namespace vedit::plugins
