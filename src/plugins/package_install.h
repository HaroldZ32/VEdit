#pragma once

#include <QString>

namespace vedit::plugins {

enum class InstallAction { Install, Replace, Remove };

bool mutateInstall(InstallAction action, const QString &rootPath, const QString &argument,
                   bool useExtraRoots, QString *error);

} // namespace vedit::plugins
