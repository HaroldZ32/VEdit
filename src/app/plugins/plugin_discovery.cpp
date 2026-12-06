#include "plugin_discovery.h"

#include "package_discovery.h"

namespace vedit::app {

QList<plugins::PluginManifest> discoverPluginManifests()
{
    QList<plugins::PluginManifest> manifests;
    const auto roots = plugins::effectivePluginRoots(plugins::defaultInstallRoot(), true);
    for (const auto &root : roots) {
        manifests.append(plugins::scanPluginRoot(root, true));
    }
    return manifests;
}

} // namespace vedit::app
