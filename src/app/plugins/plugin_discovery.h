#pragma once

#include <QList>
#include <QString>

namespace vedit::app {

struct PluginManifest {
    QString id;
    QString root;
    QString library;
};

QList<PluginManifest> discoverPluginManifests();

} // namespace vedit::app
