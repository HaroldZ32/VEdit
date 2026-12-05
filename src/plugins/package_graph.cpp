#include "package_graph.h"

#include <QSet>

#include <algorithm>
#include <utility>

namespace vedit::plugins {

PluginGraph resolvePluginGraph(const QList<PluginManifest> &candidates)
{
    QMap<QString, PluginManifest> byId;
    for (const auto &candidate : candidates) {
        if (!byId.contains(candidate.id)) {
            byId.insert(candidate.id, candidate);
        }
    }

    PluginGraph graph;
    QMap<QString, qsizetype> remaining;
    QMultiMap<QString, QString> dependants;
    QSet<QString> ready;
    for (const auto &plugin : std::as_const(byId)) {
        for (const auto &dependency : plugin.dependencies) {
            const auto provider = byId.constFind(dependency.id);
            if (provider == byId.cend() || provider->version != dependency.version) {
                const auto found = provider == byId.cend() ? QStringLiteral("absent") :
                    provider->legacy ? QStringLiteral("legacy, version unavailable") : provider->version;
                graph.rejected.insert(plugin.id, QStringLiteral("requires %1 %2 (found %3)")
                    .arg(dependency.id, dependency.version, found));
                break;
            }
        }
        if (graph.rejected.contains(plugin.id)) {
            continue;
        }
        if (plugin.dependencies.isEmpty()) {
            ready.insert(plugin.id);
        } else {
            remaining.insert(plugin.id, plugin.dependencies.size());
            for (const auto &dependency : plugin.dependencies) {
                dependants.insert(dependency.id, plugin.id);
            }
        }
    }

    while (!ready.isEmpty()) {
        auto batch = ready.values();
        ready.clear();
        std::sort(batch.begin(), batch.end());
        for (const auto &id : batch) {
            graph.ordered.append(byId.value(id));
            for (const auto &dependent : dependants.values(id)) {
                auto pending = remaining.find(dependent);
                if (pending != remaining.end() && --pending.value() == 0) {
                    remaining.erase(pending);
                    ready.insert(dependent);
                }
            }
        }
    }
    for (auto pending = remaining.cbegin(); pending != remaining.cend(); ++pending) {
        graph.rejected.insert(pending.key(), QStringLiteral("dependency cycle or rejected transitive dependency"));
    }
    return graph;
}

} // namespace vedit::plugins
