#include "plugin_host.h"

#include "package_graph.h"
#include "plugin_discovery.h"
#include "plugin_endpoint.h"
#include "plugin_wire.h"

#include <QJsonArray>
#include <QPointer>

#include <algorithm>
#include <utility>

namespace vedit::app {
namespace {

bool dependsOn(const plugins::PluginManifest &manifest, const QString &id)
{
    return std::any_of(manifest.dependencies.cbegin(), manifest.dependencies.cend(),
                       [&id](const auto &dependency) { return dependency.id == id; });
}

QJsonObject resource(const plugins::PluginManifest &manifest, const QString &key)
{
    const auto path = plugins::pluginResource(manifest.root, manifest.contributions.value(key));
    if (path.isEmpty()) {
        return {};
    }
    return {{"pluginId", manifest.id}, {"pluginRoot", manifest.root}, {"path", path}};
}

} // namespace

PluginHost::PluginHost(ApplicationShell &shell) : services_(shell) {}

PluginHost::~PluginHost()
{
    for (auto it = endpoints_.cbegin(); it != endpoints_.cend(); ++it) {
        services_.detach(it.key());
        delete it.value();
    }
}

void PluginHost::discover()
{
    if (discovered_ || stopping_) {
        return;
    }
    discovered_ = true;
    auto graph = plugins::resolvePluginGraph(discoverPluginManifests());
    for (auto it = graph.rejected.cbegin(); it != graph.rejected.cend(); ++it) {
        qWarning("PLUGIN rejected id=%s reason=%s", qPrintable(it.key()), qPrintable(it.value()));
    }
    ordered_ = std::move(graph.ordered);
    advance();
}

void PluginHost::advance()
{
    if (stopping_) {
        return;
    }
    bool settled = true;
    for (const auto &manifest : ordered_) {
        if (failed_.contains(manifest.id)) {
            continue;
        }
        const auto unavailable = std::find_if(manifest.dependencies.cbegin(), manifest.dependencies.cend(),
            [this](const auto &dependency) { return failed_.contains(dependency.id); });
        if (unavailable != manifest.dependencies.cend()) {
            failed_.insert(manifest.id);
            active_.remove(manifest.id);
            if (auto *endpoint = endpoints_.value(manifest.id)) {
                endpoint->stop();
            }
            qWarning("PLUGIN rejected id=%s reason=dependency %s unavailable",
                     qPrintable(manifest.id), qPrintable(unavailable->id));
            continue;
        }
        if (active_.contains(manifest.id)) {
            continue;
        }
        const auto waiting = std::any_of(manifest.dependencies.cbegin(), manifest.dependencies.cend(),
            [this](const auto &dependency) { return !active_.contains(dependency.id); });
        if (!waiting && !endpoints_.contains(manifest.id)) {
            if (manifest.entrypoint.isEmpty()) {
                active_.insert(manifest.id, manifest);
                qInfo("PLUGIN loaded id=%s kind=resources", qPrintable(manifest.id));
                continue;
            }
            startEndpoint(manifest);
        }
        settled = false;
    }
    if (settled && !contextSent_) {
        contextSent_ = true;
        services_.sendInitialContext();
    }
}

void PluginHost::startEndpoint(const plugins::PluginManifest &manifest)
{
    const auto id = manifest.id;
    auto *endpoint = new PluginEndpoint(manifest, {
        [this, manifest](const QString &method, const QJsonObject &params,
                         plugins::PluginServices::Reply reply, plugins::PluginServices::Reject reject) {
            dispatch(manifest, method, params, std::move(reply), std::move(reject));
        },
        [this, manifest] {
            active_.insert(manifest.id, manifest);
            qInfo("PLUGIN loaded id=%s kind=protocol", qPrintable(manifest.id));
            services_.activate(manifest.id);
            advance();
        },
        [this, id](const QString &reason) { endpointClosed(id, reason); },
        [this, id] { endpointFinished(id); }
    }, this);
    endpoints_.insert(id, endpoint);
    const QPointer<PluginEndpoint> session(endpoint);
    services_.attach(id, manifest.root, [session](const QString &method, const QJsonObject &params) {
        if (session) {
            session->notify(method, params);
        }
    });
    QTimer::singleShot(0, endpoint, [endpoint] { endpoint->start(); });
}

void PluginHost::endpointClosed(const QString &id, const QString &reason)
{
    active_.remove(id);
    services_.detach(id);
    if (!reason.isEmpty()) {
        qWarning("PLUGIN stopped id=%s reason=%s", qPrintable(id), qPrintable(reason));
        failed_.insert(id);
        advance();
    }
}

void PluginHost::endpointFinished(const QString &id)
{
    if (auto *endpoint = endpoints_.take(id)) {
        endpoint->deleteLater();
    }
    if (endpoints_.isEmpty() && shutdownDone_) {
        std::exchange(shutdownDone_, {})();
    }
}

void PluginHost::shutdown(std::function<void()> done)
{
    stopping_ = true;
    if (endpoints_.isEmpty()) {
        done();
        return;
    }
    shutdownDone_ = std::move(done);
    for (auto entry = ordered_.crbegin(); entry != ordered_.crend(); ++entry) {
        if (auto *endpoint = endpoints_.value(entry->id)) {
            endpoint->stop();
        }
    }
}

void PluginHost::dispatch(const plugins::PluginManifest &manifest, const QString &method,
                          const QJsonObject &params, plugins::PluginServices::Reply reply,
                          plugins::PluginServices::Reject reject)
{
    if (method == QStringLiteral("resource.resolve")) {
        const auto id = params.value("pluginId").toString();
        const auto key = params.value("key").toString();
        const auto dependency = active_.constFind(id);
        const auto resolved = id == manifest.id ? resource(manifest, key) :
            dependency != active_.cend() && dependsOn(manifest, id) ? resource(dependency.value(), key) : QJsonObject{};
        if (resolved.isEmpty()) {
            reject(plugins::wire::errorCode(u"notFound"), QStringLiteral("resource unavailable"));
        } else {
            reply(resolved);
        }
        return;
    }
    if (method == QStringLiteral("resource.list")) {
        const auto key = params.value("key").toString();
        QJsonArray resources;
        for (const auto &entry : std::as_const(active_)) {
            if (dependsOn(entry, manifest.id)) {
                const auto contribution = resource(entry, key);
                if (!contribution.isEmpty()) {
                    resources.append(contribution);
                }
            }
        }
        reply(QJsonObject{{"resources", resources}});
        return;
    }
    services_.dispatch(manifest.id, method, params, std::move(reply), std::move(reject));
}

} // namespace vedit::app
