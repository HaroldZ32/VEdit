#pragma once

#include <QJsonObject>
#include <QProcess>

namespace vedit::app {

class ApplicationShell;

bool preparePluginProcess(QProcess &process, const QString &program, const QString &cwd,
                          QStringList args, const QJsonObject &overrides, QString *error);
void appendPluginOutput(ApplicationShell &shell, const QByteArray &bytes, char &previousByte);

} // namespace vedit::app
