#pragma once

#include <QJsonObject>
#include <functional>

class QWidget;

namespace vedit::workspace::diagnostics {

void showSlangBuildInspection(QWidget *parent, const std::function<QJsonObject()> &inspect);

} // namespace vedit::workspace::diagnostics
