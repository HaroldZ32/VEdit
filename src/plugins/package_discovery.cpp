#include "package_discovery.h"

#include <QDir>
#include <QFileInfo>
#include <QSet>

#include <utility>

namespace vedit::plugins {

QStringList effectivePluginRoots(const QString &managedRoot, bool reportProblems)
{
    auto requested = qEnvironmentVariable("VEDIT_PLUGIN_PATH").split(QLatin1Char(':'), Qt::SkipEmptyParts);
    requested.append(managedRoot);
    QStringList roots;
    QSet<QString> scanned;
    for (const auto &path : requested) {
        if (!QDir::isAbsolutePath(path)) {
            if (reportProblems) {
                qWarning("PLUGIN ignored relative install root");
            }
            continue;
        }
        const auto root = QFileInfo(path).canonicalFilePath();
        if (!root.isEmpty() && !scanned.contains(root)) {
            scanned.insert(root);
            roots.append(root);
        }
    }
    return roots;
}

QList<PluginManifest> scanPluginRoot(const QString &root, bool reportProblems)
{
    QList<PluginManifest> manifests;
    const auto entries = QDir(root).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for (const auto &entry : entries) {
        const QFileInfo metadata(entry.absoluteFilePath() + QStringLiteral("/plugin.json"));
        if (!metadata.exists() && !metadata.isSymLink()) {
            continue;
        }
        if (entry.isSymLink()) {
            if (reportProblems) {
                qWarning("PLUGIN rejected id=%s reason=symlinked plugin directory", qPrintable(entry.fileName()));
            }
            continue;
        }
        PluginManifest manifest;
        QString error;
        if (readPluginManifest(entry.absoluteFilePath(), entry.fileName(), &manifest, &error)) {
            manifests.append(std::move(manifest));
        } else if (reportProblems) {
            qWarning("PLUGIN rejected id=%s reason=%s", qPrintable(entry.fileName()), qPrintable(error));
        }
    }
    return manifests;
}

} // namespace vedit::plugins
