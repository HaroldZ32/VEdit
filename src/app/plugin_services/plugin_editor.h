#pragma once

#include "plugins/plugin_services.h"

namespace vedit::plugins {

QJsonValue nullablePath(const QString &path);
QString activeEditorPath(const app::ApplicationShell &shell);
bool dispatchEditor(app::ApplicationShell &shell, const QString &method, const QJsonObject &params,
                    const PluginServices::Reply &reply, const PluginServices::Reject &reject);

} // namespace vedit::plugins
