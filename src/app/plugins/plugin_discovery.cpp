#include "plugin_discovery.h"

#include <vedit/plugin_v1.h>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>

namespace vedit::app {
namespace {

bool inside(const QString &root, const QString &path)
{
    const QString relative = QDir(root).relativeFilePath(path);
    return !path.isEmpty() && relative != QStringLiteral(".") &&
        relative != QStringLiteral("..") && !relative.startsWith(QStringLiteral("../")) &&
        !QDir::isAbsolutePath(relative);
}

QStringList searchRoots()
{
    QStringList roots = qEnvironmentVariable("VEDIT_PLUGIN_PATH").split(
        QLatin1Char(':'), Qt::SkipEmptyParts);
    QString dataHome = qEnvironmentVariable("VEDIT_HOST_XDG_DATA_HOME");
    if (!QDir::isAbsolutePath(dataHome)) {
        dataHome = qEnvironmentVariable("XDG_DATA_HOME");
    }
    if (!QDir::isAbsolutePath(dataHome)) {
        dataHome = QDir::home().filePath(QStringLiteral(".local/share"));
    }
    roots.append(QDir(dataHome).filePath(QStringLiteral("vedit/plugins")));
    return roots;
}

PluginManifest readManifest(const QFileInfo &entry, const QString &installRoot)
{
    const QString id = entry.fileName();
    const QString root = entry.canonicalFilePath();
    const QFileInfo manifest(QDir(entry.absoluteFilePath()).filePath(QStringLiteral("plugin.json")));
    if (!manifest.exists() && !manifest.isSymLink()) {
        return {};
    }
    const auto reject = [&](const char *reason) -> PluginManifest {
        qWarning("PLUGIN rejected id=%s reason=%s", qPrintable(id), reason);
        return {};
    };
    static const QRegularExpression validId(QStringLiteral("\\A[a-z0-9][a-z0-9_-]*\\z"));
    if (!validId.match(id).hasMatch() || !inside(installRoot, root) ||
        !manifest.isFile() || !inside(root, manifest.canonicalFilePath())) {
        return reject("invalid manifest location or id");
    }
    constexpr qint64 maxManifestSize = 64 * 1024;
    QFile file(manifest.canonicalFilePath());
    if (!file.open(QIODevice::ReadOnly) || file.size() > maxManifestSize) {
        return reject("cannot read manifest");
    }
    const QJsonObject json = QJsonDocument::fromJson(file.read(maxManifestSize + 1)).object();
    if (json.value(QStringLiteral("id")).toString() != id ||
        json.value(QStringLiteral("name")).toString().trimmed().isEmpty()) {
        return reject("invalid manifest fields");
    }
    if (json.value(QStringLiteral("abi")).toInt() != VEDIT_PLUGIN_ABI_V1) {
        return reject("unsupported manifest ABI");
    }
    const QString relative = json.value(QStringLiteral("library")).toString();
    if (relative.isEmpty() || QDir::isAbsolutePath(relative) || relative.contains(QChar::Null) ||
        relative.split(QLatin1Char('/')).contains(QStringLiteral(".."))) {
        return reject("invalid library path");
    }
    const QFileInfo library(QDir(root).filePath(relative));
    const QString canonicalLibrary = library.canonicalFilePath();
    if (!library.isFile() || !inside(root, canonicalLibrary)) {
        return reject("library missing or outside plugin directory");
    }
    return {id, root, canonicalLibrary};
}

} // namespace

QList<PluginManifest> discoverPluginManifests()
{
    QSet<QString> scanned;
    QList<PluginManifest> manifests;
    for (const QString &requested : searchRoots()) {
        if (!QDir::isAbsolutePath(requested)) {
            qWarning("PLUGIN ignored relative install root");
            continue;
        }
        const QString root = QFileInfo(requested).canonicalFilePath();
        if (root.isEmpty() || scanned.contains(root)) {
            continue;
        }
        scanned.insert(root);
        const auto entries = QDir(root).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
        for (const auto &entry : entries) {
            auto manifest = readManifest(entry, root);
            if (!manifest.id.isEmpty()) {
                manifests.append(std::move(manifest));
            }
        }
    }
    return manifests;
}

} // namespace vedit::app
