#pragma once

#include <QJsonArray>
#include <QJsonValue>
#include <QWidget>

#include <functional>

class QVBoxLayout;

namespace vedit::plugins {

int validateControlContents(const QJsonArray &controls, QString *message);

class PluginControls final : public QWidget {
public:
    using Activated = std::function<void(const QString &, const QJsonValue &)>;

    explicit PluginControls(Activated activated);
    void setControls(const QJsonArray &specs);

private:
    Activated activated_;
    QVBoxLayout *layout_;
    QWidget *controls_ = nullptr;
};

} // namespace vedit::plugins
