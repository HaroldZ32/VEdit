#include "package_install.h"
#include "package_archive.h"
#include "package_discovery.h"
#include "package_graph.h"

#include <linux/fs.h>
#include <sys/syscall.h>
#include <unistd.h>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLockFile>
#include <QTemporaryDir>

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <optional>

namespace vedit::plugins {
namespace {

bool fail(QString *error, const QString &message)
{
    *error = message;
    return false;
}

bool hasInstalledIdentity(const QFileInfo &directory, const QString &id)
{
    if (!directory.isDir() || directory.isSymLink()) {
        return false;
    }
    const QFileInfo info(QDir(directory.filePath()).filePath(QStringLiteral("plugin.json")));
    QFile manifest(info.filePath());
    if (!info.isFile() || info.isSymLink() || !manifest.open(QIODevice::ReadOnly)) {
        return false;
    }
    const auto bytes = manifest.read(MaxManifestBytes + 1);
    return bytes.size() <= MaxManifestBytes &&
        QJsonDocument::fromJson(bytes).object().value("id").toString() == id;
}

QString incomingFailure(const PluginManifest &incoming, const QList<PluginManifest> &candidates,
                        const PluginGraph &effective)
{
    const auto sameId = [&](const PluginManifest &candidate) { return candidate.id == incoming.id; };
    const auto selected = std::find_if(candidates.cbegin(), candidates.cend(), sameId);
    if (selected == candidates.cend() || selected->root == incoming.root) {
        return effective.rejected.value(incoming.id);
    }
    auto withoutShadow = candidates;
    withoutShadow.removeIf([&](const PluginManifest &candidate) {
        return sameId(candidate) && candidate.root != incoming.root;
    });
    return resolvePluginGraph(withoutShadow).rejected.value(incoming.id);
}

bool validateGraph(const QString &managedRoot, const QString &editedId,
                   const std::optional<PluginManifest> &incoming, bool useExtraRoots, QString *error)
{
    const auto roots = useExtraRoots ? effectivePluginRoots(managedRoot) : QStringList{managedRoot};
    QList<PluginManifest> before;
    QList<PluginManifest> after;
    for (const auto &root : roots) {
        const auto installed = scanPluginRoot(root);
        before.append(installed);
        if (root != managedRoot) {
            after.append(installed);
            continue;
        }
        for (const auto &candidate : installed) {
            if (candidate.id != editedId) {
                after.append(candidate);
            }
        }
        if (incoming) {
            after.append(*incoming);
        }
    }

    const auto prior = resolvePluginGraph(before);
    const auto next = resolvePluginGraph(after);
    QMap<QString, QString> rejected;
    for (const auto &plugin : prior.ordered) {
        const auto failure = next.rejected.constFind(plugin.id);
        if (plugin.id != editedId && failure != next.rejected.cend()) {
            rejected.insert(plugin.id, failure.value());
        }
    }
    if (incoming) {
        const auto failure = incomingFailure(*incoming, after, next);
        if (!failure.isEmpty()) {
            rejected.insert(editedId, failure);
        }
    }
    if (rejected.isEmpty()) {
        return true;
    }
    QStringList findings;
    for (auto failure = rejected.cbegin(); failure != rejected.cend(); ++failure) {
        findings.append(QStringLiteral("%1: %2").arg(failure.key(), failure.value()));
    }
    return fail(error, findings.join(QStringLiteral("; ")));
}

bool publish(InstallAction action, const QString &from, const QString &to, QString *error)
{
    const auto source = QFile::encodeName(from);
    const auto destination = QFile::encodeName(to);
    if (action == InstallAction::Replace) {
        if (::syscall(SYS_renameat2, AT_FDCWD, source.constData(), AT_FDCWD,
                      destination.constData(), RENAME_EXCHANGE) == 0) {
            return true;
        }
        if (errno == ENOSYS || errno == EINVAL || errno == EOPNOTSUPP) {
            return fail(error, QStringLiteral("filesystem or kernel does not support atomic plugin replacement"));
        }
    } else if (action == InstallAction::Install) {
        if (::syscall(SYS_renameat2, AT_FDCWD, source.constData(), AT_FDCWD,
                      destination.constData(), RENAME_NOREPLACE) == 0) {
            return true;
        }
        if ((errno == ENOSYS || errno == EINVAL || errno == EOPNOTSUPP) &&
            ::rename(source.constData(), destination.constData()) == 0) {
            return true;
        }
    } else if (::rename(source.constData(), destination.constData()) == 0) {
        return true;
    }
    return fail(error, QStringLiteral("cannot publish installation change: %1")
        .arg(QString::fromLocal8Bit(std::strerror(errno))));
}

} // namespace

bool mutateInstall(InstallAction action, const QString &rootPath, const QString &argument,
                   bool useExtraRoots, QString *error)
{
    if (action == InstallAction::Remove && !validPluginId(argument)) {
        return fail(error, QStringLiteral("invalid plugin ID: %1").arg(argument));
    }
    const auto absolute = QDir::cleanPath(rootPath);
    if (!QDir::isAbsolutePath(absolute) || absolute == QStringLiteral("/") || !QDir().mkpath(absolute)) {
        return fail(error, QStringLiteral("cannot open install root: %1").arg(rootPath));
    }
    const auto canonical = QFileInfo(absolute).canonicalFilePath();
    if (canonical.isEmpty() || canonical == QStringLiteral("/")) {
        return fail(error, QStringLiteral("invalid install root: %1").arg(rootPath));
    }
    const QDir root(canonical);
    QLockFile lock(root.filePath(QStringLiteral(".vedit-vepk.lock")));
    lock.setStaleLockTime(0);
    if (!lock.tryLock(0)) {
        return fail(error, QStringLiteral("cannot lock install root (busy or unwritable): %1").arg(canonical));
    }
    QTemporaryDir staging(root.filePath(QStringLiteral(".vedit-vepk-XXXXXX")));
    if (!staging.isValid()) {
        return fail(error, staging.errorString());
    }

    std::optional<PluginManifest> replacement;
    QString id = argument;
    if (action != InstallAction::Remove) {
        QByteArray json;
        replacement.emplace();
        if (!readPluginPackage(argument, staging.path(), &*replacement, &json, error)) {
            return false;
        }
        id = replacement->id;
    }
    const auto installed = root.filePath(id);
    const QFileInfo existing(installed);
    if (action == InstallAction::Install && (existing.exists() || existing.isSymLink())) {
        return fail(error, QStringLiteral("plugin %1 already exists, use replace").arg(id));
    }
    if (action != InstallAction::Install && !hasInstalledIdentity(existing, id)) {
        return fail(error, QStringLiteral("plugin %1 is missing or lacks a readable matching manifest").arg(id));
    }
    if (replacement) {
        replacement->root = installed;
    }
    if (!validateGraph(canonical, id, replacement, useExtraRoots, error)) {
        return false;
    }
    const auto staged = staging.filePath(id);
    return action == InstallAction::Remove ? publish(action, installed, staged, error) :
        publish(action, staged, installed, error);
}

} // namespace vedit::plugins
