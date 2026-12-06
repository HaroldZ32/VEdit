#pragma once

#include "package_manifest.h"

namespace vedit::app {

QList<plugins::PluginManifest> discoverPluginManifests();

} // namespace vedit::app
