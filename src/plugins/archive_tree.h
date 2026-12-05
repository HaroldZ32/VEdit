#pragma once

#include "package_manifest.h"

#include <QMap>

namespace vedit::plugins {

inline constexpr qint64 MaxPackageBytes = 16LL * 1024 * 1024 * 1024;
inline constexpr qint64 MaxFileBytes = 4LL * 1024 * 1024 * 1024;

class ArchiveTree {
public:
    enum class Kind { Directory, File, Link };
    struct Entry {
        Kind kind;
        QString target;
        bool executable;
    };

    bool add(const QString &path, Entry entry, qint64 bytes, QString *error);
    bool validate(const PluginManifest &manifest, QString *error) const;
    const QMap<QString, Entry> &entries() const { return entries_; }

private:
    QString resolve(const QString &path, const QString &root) const;

    QMap<QString, Entry> entries_;
    qint64 bytes_ = 0;
    qsizetype pathCharacters_ = 0;
};

} // namespace vedit::plugins
