#pragma once

#include "path_display.h"

#include <QDir>
#include <QFileInfo>
#include <QString>

namespace vedit::workbench {

inline QString projectRelativePath(const QString &root, const QString &path)
{
    const QString base = paths::normalizedRoot(root);
    if (base.isEmpty() || !QDir::isAbsolutePath(path)) {
        return {};
    }
    const QString relative = QDir(base).relativeFilePath(QDir::cleanPath(path));
    return relative == QLatin1String(".") || QDir::isAbsolutePath(relative) ? QString() : relative;
}

inline QString normalizedFilePath(const QString &path)
{
    if (!QDir::isAbsolutePath(path)) {
        return {};
    }
    const QFileInfo info(path);
    const QString canonical = info.canonicalFilePath();
    return canonical.isEmpty() ? QDir::cleanPath(path) : canonical;
}

} // namespace vedit::workbench
