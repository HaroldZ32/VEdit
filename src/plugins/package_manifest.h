#pragma once

#include <QByteArray>
#include <QList>
#include <QMap>
#include <QString>

namespace vedit::plugins {

inline constexpr auto PackageTarget = "linux-x86_64";
inline constexpr auto PackageRuntime = "vedit-linux-x86_64-v1";
inline constexpr qsizetype MaxManifestBytes = 64 * 1024;

struct PluginDependency {
    QString id;
    QString version;
};

struct PluginManifest {
    QString id;
    QString name;
    QString root;
    QString entrypoint;
    QString version;
    QMap<QString, QString> contributions;
    QList<PluginDependency> dependencies;
};

QString defaultInstallRoot();
bool validPluginId(const QString &id);
bool validPackagePath(const QString &path);
bool parsePluginManifest(const QByteArray &bytes, const QString &id, PluginManifest *result,
                         QString *error);
bool readPluginManifest(const QString &root, const QString &id, PluginManifest *result,
                        QString *error);
QString pluginResource(const QString &root, const QString &relative);
QString pluginExecutable(const QString &root, const QString &relative);

} // namespace vedit::plugins
