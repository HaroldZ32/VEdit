#pragma once

#include "package_manifest.h"

#include <QStringList>

namespace vedit::plugins {

QStringList effectivePluginRoots(const QString &managedRoot, bool reportProblems = false);
QList<PluginManifest> scanPluginRoot(const QString &root, bool reportProblems = false);

} // namespace vedit::plugins
