#include "archive_tree.h"

#include <QDir>
#include <QStringList>

#include <deque>

namespace vedit::plugins {
namespace {

bool validLink(const QString &value)
{
    if (value.isEmpty() || value.toUtf8().size() > 4095 || QDir::isAbsolutePath(value)) {
        return false;
    }
    for (const auto &part : value.split(QLatin1Char('/'))) {
        if (part != QStringLiteral(".") && part != QStringLiteral("..") && !validPackagePath(part)) {
            return false;
        }
    }
    return true;
}

} // namespace

bool ArchiveTree::add(const QString &path, Entry entry, qint64 bytes, QString *error)
{
    if (!validPackagePath(path) || (entry.kind == Kind::Link && !validLink(entry.target))) {
        *error = QStringLiteral("invalid archive path or symbolic link: %1").arg(path);
        return false;
    }
    const auto characters = path.size() + entry.target.size();
    constexpr qsizetype maxPathCharacters = 32 * 1024 * 1024;
    if (entries_.contains(path) || entries_.size() >= 200'000 || bytes < 0 ||
        bytes > MaxFileBytes || bytes > MaxPackageBytes - bytes_ ||
        characters > maxPathCharacters - pathCharacters_) {
        *error = QStringLiteral("duplicate archive path or package limits exceeded: %1").arg(path);
        return false;
    }
    entries_.insert(path, std::move(entry));
    bytes_ += bytes;
    pathCharacters_ += characters;
    return true;
}

QString ArchiveTree::resolve(const QString &path, const QString &root) const
{
    const auto parts = path.split(QLatin1Char('/'));
    std::deque<QString> pending(parts.cbegin(), parts.cend());
    QStringList resolved;
    unsigned int hops = 0;
    while (!pending.empty()) {
        auto next = std::move(pending.front());
        pending.pop_front();
        if (next == QStringLiteral(".")) {
            continue;
        }
        if (next == QStringLiteral("..")) {
            if (resolved.size() <= 1) {
                return {};
            }
            resolved.removeLast();
            continue;
        }
        resolved.append(next);
        const auto entry = entries_.constFind(resolved.join(QLatin1Char('/')));
        if (entry == entries_.cend()) {
            return {};
        }
        if (entry->kind == Kind::Link) {
            if (++hops > 40) {
                return {};
            }
            resolved.removeLast();
            const auto target = entry->target.split(QLatin1Char('/'));
            pending.insert(pending.begin(), target.cbegin(), target.cend());
        } else if (entry->kind == Kind::File && !pending.empty()) {
            return {};
        }
    }
    return !resolved.isEmpty() && resolved.front() == root
        ? resolved.join(QLatin1Char('/')) : QString{};
}

bool ArchiveTree::validate(const PluginManifest &manifest, QString *error) const
{
    const auto root = manifest.id;
    const auto prefix = root + QLatin1Char('/');
    const auto top = entries_.constFind(root);
    const auto metadata = entries_.constFind(prefix + QStringLiteral("plugin.json"));
    if (top == entries_.cend() || top->kind != Kind::Directory ||
        metadata == entries_.cend() || metadata->kind != Kind::File) {
        *error = QStringLiteral("package must contain a single plugin-ID directory with a regular plugin.json");
        return false;
    }
    for (auto entry = entries_.cbegin(); entry != entries_.cend(); ++entry) {
        const auto &path = entry.key();
        if (path == root) {
            continue;
        }
        const auto parentPath = path.left(path.lastIndexOf(QLatin1Char('/')));
        const auto parent = entries_.constFind(parentPath);
        if (!path.startsWith(prefix) || parent == entries_.cend() || parent->kind != Kind::Directory) {
            *error = QStringLiteral("archive entry is outside the plugin or lacks a real parent directory: %1").arg(path);
            return false;
        }
        if (entry->kind == Kind::Link) {
            const auto target = resolve(path, root);
            if (target.isEmpty() || parentPath == target || parentPath.startsWith(target + QLatin1Char('/'))) {
                *error = QStringLiteral("escaping, dangling, or cyclic symbolic link: %1").arg(path);
                return false;
            }
        }
    }

    const auto validateResource = [&](const QString &key, const QString &relative) {
        if (relative.isEmpty()) {
            return true;
        }
        const auto resolved = entries_.constFind(resolve(prefix + relative, root));
        if (resolved != entries_.cend() && resolved->kind == Kind::File) {
            return true;
        }
        *error = QStringLiteral("manifest resource %1 is missing or is not a contained regular file: %2")
            .arg(key, relative);
        return false;
    };
    if (!manifest.entrypoint.isEmpty()) {
        const auto executable = entries_.constFind(resolve(prefix + manifest.entrypoint, root));
        if (executable == entries_.cend() || executable->kind != Kind::File || !executable->executable) {
            *error = QStringLiteral("entrypoint must resolve to a contained executable regular file: %1")
                .arg(manifest.entrypoint);
            return false;
        }
    }
    for (auto resource = manifest.contributions.cbegin(); resource != manifest.contributions.cend(); ++resource) {
        if (!validateResource(resource.key(), resource.value())) {
            return false;
        }
    }
    return true;
}

} // namespace vedit::plugins
