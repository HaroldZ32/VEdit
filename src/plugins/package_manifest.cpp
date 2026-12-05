#include "package_manifest.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

#include <algorithm>
#include <sys/stat.h>
#include <QSet>

namespace vedit::plugins {
namespace {

bool fail(QString *error, const QString &message)
{
    *error = message;
    return false;
}

bool validVersion(const QString &version)
{
    static const QRegularExpression pattern(
        QStringLiteral("\\A(0|[1-9][0-9]{0,8})\\.(0|[1-9][0-9]{0,8})\\.(0|[1-9][0-9]{0,8})\\z"));
    return pattern.match(version).hasMatch();
}

bool readDependencies(const QJsonValue &value, PluginManifest &manifest, QString *error)
{
    const auto dependencies = value.toArray();
    if (!value.isArray() || dependencies.size() > 128) {
        return fail(error, QStringLiteral("dependencies must be an array of at most 128 entries"));
    }
    QSet<QString> ids;
    for (const auto &dependency : dependencies) {
        const PluginDependency entry{dependency.toObject().value("id").toString(),
                                     dependency.toObject().value("version").toString()};
        if (!validPluginId(entry.id) || !validVersion(entry.version) || entry.id == manifest.id ||
            ids.contains(entry.id)) {
            return fail(error, QStringLiteral("invalid, self, or duplicate dependency: %1").arg(entry.id));
        }
        ids.insert(entry.id);
        manifest.dependencies.append(entry);
    }
    return true;
}

bool readContributionEntries(const QJsonObject &object, const QString &prefix,
                             QMap<QString, QString> &resources, QString *error)
{
    for (auto entry = object.constBegin(); entry != object.constEnd(); ++entry) {
        const auto component = entry.key();
        const auto key = prefix.isEmpty() ? component : prefix + QLatin1Char('.') + component;
        const auto isControl = [](QChar ch) { return ch.category() == QChar::Other_Control; };
        if (component.isEmpty() || component.contains(QLatin1Char('.')) || key.toUtf8().size() > 1024 ||
            std::any_of(component.cbegin(), component.cend(), isControl)) {
            return fail(error, QStringLiteral("invalid contribution key in %1")
                .arg(prefix.isEmpty() ? QStringLiteral("contributions") : prefix));
        }
        const auto value = entry.value();
        if (value.isObject()) {
            if (!readContributionEntries(value.toObject(), key, resources, error)) {
                return false;
            }
            continue;
        }
        const auto relative = value.toString();
        if (!validPackagePath(relative)) {
            return fail(error, QStringLiteral("contribution %1 must name a package-relative path").arg(key));
        }
        resources.insert(key, relative);
    }
    return true;
}

bool readContributions(const QJsonValue &value, PluginManifest &manifest, QString *error)
{
    if (!value.isUndefined() && !value.isObject()) {
        return fail(error, QStringLiteral("contributions must be an object"));
    }
    return readContributionEntries(value.toObject(), {}, manifest.contributions, error);
}

} // namespace

QString defaultInstallRoot()
{
    auto dataHome = qEnvironmentVariable("VEDIT_HOST_XDG_DATA_HOME");
    if (!QDir::isAbsolutePath(dataHome)) {
        dataHome = qEnvironmentVariable("XDG_DATA_HOME");
    }
    if (!QDir::isAbsolutePath(dataHome)) {
        dataHome = QDir::home().filePath(QStringLiteral(".local/share"));
    }
    return QDir(dataHome).filePath(QStringLiteral("vedit/plugins"));
}

bool validPluginId(const QString &id)
{
    static const QRegularExpression pattern(QStringLiteral("\\A[a-z0-9][a-z0-9_-]{0,127}\\z"));
    return pattern.match(id).hasMatch();
}

bool validPackagePath(const QString &path)
{
    if (path.isEmpty() || path.toUtf8().size() > 4095 || path.contains(QLatin1Char('\\'))) {
        return false;
    }
    for (const auto &part : path.split(QLatin1Char('/'))) {
        if (part.isEmpty() || part == QStringLiteral(".") || part == QStringLiteral("..") ||
            part.toUtf8().size() > 255) {
            return false;
        }
        for (const auto ch : part) {
            if (ch.category() == QChar::Other_Control) {
                return false;
            }
        }
    }
    return true;
}

bool parsePluginManifest(const QByteArray &bytes, const QString &id, PluginManifest *result,
                         QString *error)
{
    if (bytes.size() > MaxManifestBytes) {
        return fail(error, QStringLiteral("plugin.json exceeds 64 KiB"));
    }
    const auto doc = QJsonDocument::fromJson(bytes);
    if (!doc.isObject()) {
        return fail(error, QStringLiteral("plugin.json must be a JSON object"));
    }
    const auto json = doc.object();
    PluginManifest manifest;
    manifest.id = json.value("id").toString();
    manifest.name = json.value("name").toString();
    if (!validPluginId(manifest.id) || (!id.isEmpty() && manifest.id != id) ||
        manifest.name.trimmed().isEmpty() || manifest.name.contains(QChar::Null)) {
        return fail(error, QStringLiteral("invalid manifest ID or name"));
    }
    if (json.value("schema").toInt() != 2) {
        return fail(error, QStringLiteral("unsupported manifest schema (expected 2)"));
    }
    if (json.contains("library") || json.contains("abi")) {
        return fail(error, QStringLiteral("native plugin manifest fields library and abi are unsupported"));
    }
    manifest.entrypoint = json.value("entrypoint").toString();
    if (json.contains("entrypoint") && !validPackagePath(manifest.entrypoint)) {
        return fail(error, QStringLiteral("entrypoint must be a package-relative path"));
    }
    manifest.version = json.value("version").toString();
    if (!validVersion(manifest.version)) {
        return fail(error, QStringLiteral("version must be canonical MAJOR.MINOR.PATCH"));
    }
    if (json.value("target").toString() != QLatin1String(PackageTarget) ||
        json.value("runtime").toString() != QLatin1String(PackageRuntime)) {
        return fail(error, QStringLiteral("unsupported package target or runtime"));
    }
    if (!readDependencies(json.value("dependencies"), manifest, error) ||
        !readContributions(json.value("contributions"), manifest, error)) {
        return false;
    }
    if (manifest.entrypoint.isEmpty() && manifest.contributions.isEmpty()) {
        return fail(error, QStringLiteral("manifest requires entrypoint or at least one resource contribution"));
    }
    *result = std::move(manifest);
    return true;
}

QString pluginResource(const QString &root, const QString &relative)
{
    if (!validPackagePath(relative)) {
        return {};
    }
    const QFileInfo file(QDir(root).filePath(relative));
    const auto canonical = file.canonicalFilePath();
    return file.isFile() && canonical.startsWith(root + QLatin1Char('/')) ? canonical : QString{};
}

QString pluginExecutable(const QString &root, const QString &relative)
{
    if (QFileInfo(root).canonicalFilePath() != root) {
        return {};
    }
    const auto executable = pluginResource(root, relative);
    struct stat info{};
    if (executable.isEmpty() || !QFileInfo(executable).isExecutable() ||
        ::stat(QFile::encodeName(executable).constData(), &info) != 0 ||
        !S_ISREG(info.st_mode) || (info.st_mode & (S_ISUID | S_ISGID))) {
        return {};
    }
    return executable;
}

bool readPluginManifest(const QString &root, const QString &id, PluginManifest *result,
                        QString *error)
{
    const QFileInfo dir(root);
    const auto canonical = dir.canonicalFilePath();
    if (!dir.isDir() || dir.isSymLink() || canonical.isEmpty()) {
        return fail(error, QStringLiteral("plugin root must be a directory"));
    }
    const QFileInfo info(QDir(canonical).filePath(QStringLiteral("plugin.json")));
    QFile file(info.filePath());
    if (!info.isFile() || info.isSymLink() || !file.open(QIODevice::ReadOnly)) {
        return fail(error, QStringLiteral("plugin.json must be a readable regular file"));
    }
    PluginManifest manifest;
    if (!parsePluginManifest(file.read(MaxManifestBytes + 1), id, &manifest, error)) {
        return false;
    }
    manifest.root = canonical;
    if (!manifest.entrypoint.isEmpty() && pluginExecutable(canonical, manifest.entrypoint).isEmpty()) {
        return fail(error, QStringLiteral("entrypoint must resolve to an executable regular file inside the plugin directory"));
    }
    for (auto resource = manifest.contributions.cbegin(); resource != manifest.contributions.cend(); ++resource) {
        if (pluginResource(canonical, resource.value()).isEmpty()) {
            return fail(error, QStringLiteral("contribution %1 missing or outside plugin directory: %2")
                .arg(resource.key(), resource.value()));
        }
    }
    *result = std::move(manifest);
    return true;
}

} // namespace vedit::plugins
