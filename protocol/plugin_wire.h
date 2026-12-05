#pragma once

#include <QJsonObject>
#include <QStringView>

namespace vedit::plugins::wire {

const QJsonObject &catalog();
QJsonObject operation(QStringView method);
bool validateParams(QStringView method, const QJsonValue &params);
bool validateResult(QStringView method, const QJsonValue &result);
bool validId(const QJsonValue &id);
int limit(QStringView name);
int errorCode(QStringView name);

} // namespace vedit::plugins::wire
