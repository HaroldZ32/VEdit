#include "plugin_instance.h"

#include "app_shell.h"
#include "panel_registry.h"

#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QVBoxLayout>

#include <algorithm>

namespace vedit::app {
namespace {

PluginControl *findControl(PluginPanel *panel, const QString &id)
{
    if (!panel) {
        return nullptr;
    }
    auto it = std::find_if(panel->controls.begin(), panel->controls.end(), [&](const auto &control) {
        return control.id == id;
    });
    return it == panel->controls.end() ? nullptr : &*it;
}

void updateWidget(const PluginControl &control)
{
    if (auto *label = qobject_cast<QLabel *>(control.widget.data())) {
        label->setText(control.text);
    } else if (auto *button = qobject_cast<QPushButton *>(control.widget.data())) {
        QString label = control.text;
        button->setText(label.replace(QLatin1Char('&'), QStringLiteral("&&")));
    } else if (auto *input = qobject_cast<QLineEdit *>(control.widget.data())) {
        input->setText(control.text);
    } else if (auto *text = qobject_cast<QPlainTextEdit *>(control.widget.data())) {
        text->setPlainText(control.text);
    }
}

} // namespace

int32_t PluginInstance::addControl(void *context, const char *panelId, const char *id,
                                   uint32_t kind, const char *text)
{
    auto &self = *static_cast<PluginInstance *>(context);
    if (!self.allowsUi() || self.phase_ != Phase::Registering) {
        return VEDIT_PLUGIN_ERROR;
    }
    static const QRegularExpression validId(QStringLiteral("\\A[A-Za-z0-9][A-Za-z0-9_.-]*\\z"));
    const QString localId = QString::fromUtf8(id);
    auto *panel = self.findPanel(QString::fromUtf8(panelId));
    if (!panel || panel->nativeWidget || !validId.match(localId).hasMatch() || findControl(panel, localId) ||
        !text || kind < VEDIT_PLUGIN_CONTROL_LABEL || kind > VEDIT_PLUGIN_CONTROL_TEXT) {
        return self.invalidRegistration();
    }
    panel->controls.append({localId, kind, QString::fromUtf8(text), {}});
    return VEDIT_PLUGIN_OK;
}

int32_t PluginInstance::setControlText(void *context, const char *panelId, const char *id,
                                       const char *text)
{
    auto &self = *static_cast<PluginInstance *>(context);
    if (!self.allowsUi() || text == nullptr) {
        return VEDIT_PLUGIN_ERROR;
    }
    auto *control = findControl(self.findPanel(QString::fromUtf8(panelId)), QString::fromUtf8(id));
    if (!control) {
        return VEDIT_PLUGIN_ERROR;
    }
    control->text = QString::fromUtf8(text);
    updateWidget(*control);
    return VEDIT_PLUGIN_OK;
}

int32_t PluginInstance::showPanel(void *context, const char *panelId)
{
    auto &self = *static_cast<PluginInstance *>(context);
    if (!self.allowsUi()) {
        return VEDIT_PLUGIN_ERROR;
    }
    auto *panel = self.findPanel(QString::fromUtf8(panelId));
    if (!panel) {
        return VEDIT_PLUGIN_ERROR;
    }
    if (self.phase_ == Phase::Registering) {
        panel->showOnStart = true;
    } else {
        self.shell_.panels()->showPanel(self.qualified(panel->id), &self.shell_);
    }
    return VEDIT_PLUGIN_OK;
}

QWidget *PluginInstance::createPanel(PluginPanel &panel)
{
    if (panel.nativeWidget) {
        return panel.nativeWidget->data();
    }
    auto *content = new QWidget;
    content->setObjectName(qualified(panel.id));
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(8);
    QLabel *label = nullptr;
    bool expanding = false;
    for (auto &control : panel.controls) {
        QWidget *widget = nullptr;
        switch (control.kind) {
        case VEDIT_PLUGIN_CONTROL_LABEL: {
            auto *next = new QLabel(content);
            next->setTextFormat(Qt::PlainText);
            next->setWordWrap(true);
            widget = next;
            break;
        }
        case VEDIT_PLUGIN_CONTROL_BUTTON: {
            auto *button = new QPushButton(content);
            connect(button, &QPushButton::clicked, this, [this, id = control.id, panelId = panel.id] {
                enqueue(VEDIT_PLUGIN_EVENT_CONTROL, id, panelId);
            });
            widget = button;
            break;
        }
        case VEDIT_PLUGIN_CONTROL_INPUT: {
            auto *input = new QLineEdit(content);
            if (label) {
                label->setBuddy(input);
            } else {
                input->setAccessibleName(control.id);
            }
            connect(input, &QLineEdit::returnPressed, this,
                    [this, input, id = control.id, panelId = panel.id] {
                enqueue(VEDIT_PLUGIN_EVENT_CONTROL, id, panelId, input->text());
            });
            widget = input;
            break;
        }
        case VEDIT_PLUGIN_CONTROL_TEXT: {
            auto *text = new QPlainTextEdit(content);
            text->setReadOnly(true);
            text->setAccessibleName(control.id);
            widget = text;
            expanding = true;
            break;
        }
        }
        label = qobject_cast<QLabel *>(widget);
        widget->setObjectName(qualified(panel.id + QLatin1Char('.') + control.id));
        control.widget = widget;
        updateWidget(control);
        layout->addWidget(widget);
    }
    if (!expanding) {
        layout->addStretch();
    }
    return content;
}

} // namespace vedit::app
