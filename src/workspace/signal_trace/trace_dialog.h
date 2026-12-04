#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QString>

#include <functional>

class QWidget;
class QDialog;

namespace vedit::workspace::signal_trace {
struct Location {
    QString file;
    int line = 0;
    int column = 0;
};

using ActivateEndpoint = std::function<void(const Location &, const QString &signalPath)>;

Location locationOf(const QJsonObject &object);
bool jumpTo(QWidget *host, const Location &location);
QDialog *showResults(QWidget *host, const QString &title, const QJsonObject &answer, bool full,
                     const QByteArray &headerState, const ActivateEndpoint &activateEndpoint);
}
