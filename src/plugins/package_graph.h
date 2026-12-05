#pragma once

#include "package_manifest.h"

#include <QMap>

namespace vedit::plugins {

struct PluginGraph {
    QList<PluginManifest> ordered;
    QMap<QString, QString> rejected;
};

PluginGraph resolvePluginGraph(const QList<PluginManifest> &candidates);

} // namespace vedit::plugins
