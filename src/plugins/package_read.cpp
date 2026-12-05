#include "package_archive.h"
#include "archive_tree.h"
#include "xz_input.h"

#include <archive_entry.h>
#include <unistd.h>

#include <QDir>
#include <QFileInfo>

#include <memory>

namespace vedit::plugins {
namespace {

using Kind = ArchiveTree::Kind;

bool fail(QString *error, const QString &message)
{
    *error = message;
    return false;
}

bool readFile(archive *handle, const QString &destination, qint64 size, QByteArray *bytes, QString *error)
{
    QFile file(destination);
    if (!destination.isEmpty() && (!QDir().mkpath(QFileInfo(file).absolutePath()) ||
        !file.open(QIODevice::WriteOnly | QIODevice::NewOnly))) {
        return fail(error, QStringLiteral("cannot create staged file %1: %2").arg(destination, file.errorString()));
    }
    std::array<char, 64 * 1024> buffer;
    while (size > 0) {
        const auto got = archive_read_data(handle, buffer.data(), qMin(size, qint64(buffer.size())));
        if (got <= 0) {
            return fail(error, archiveError(handle));
        }
        if (bytes) {
            bytes->append(buffer.data(), got);
        }
        if (file.isOpen() && file.write(buffer.data(), got) != got) {
            return fail(error, QStringLiteral("cannot write staged file %1: %2").arg(destination, file.errorString()));
        }
        size -= got;
    }
    if (file.isOpen() && !file.flush()) {
        return fail(error, file.errorString());
    }
    return true;
}

bool readEntry(archive *handle, archive_entry *entry, const QString &staging, ArchiveTree &tree,
               QString &manifestRoot, QByteArray &json, QString *error)
{
    const auto *name = archive_entry_pathname_utf8(entry);
    auto path = QString::fromUtf8(name);
    const auto *link = archive_entry_symlink_utf8(entry);
    const auto size = archive_entry_size(entry);
    const auto type = archive_entry_filetype(entry);
    if (!name || path.toUtf8() != QByteArray(name) || archive_entry_hardlink(entry) ||
        archive_entry_sparse_count(entry) != 0 || (type != AE_IFREG && size != 0)) {
        return fail(error, QStringLiteral("unsupported or malformed tar entry: %1").arg(path));
    }
    const bool executable = (archive_entry_perm(entry) & 0111) != 0;
    if (type == AE_IFDIR) {
        if (path.endsWith(QLatin1Char('/'))) {
            path.chop(1);
        }
        return tree.add(path, {Kind::Directory, {}, true}, 0, error);
    }
    if (type == AE_IFLNK && link) {
        const auto target = QString::fromUtf8(link);
        if (target.toUtf8() != QByteArray(link)) {
            return fail(error, QStringLiteral("invalid UTF-8 symbolic link target: %1").arg(path));
        }
        return tree.add(path, {Kind::Link, target, false}, 0, error);
    }
    if (type != AE_IFREG) {
        return fail(error, QStringLiteral("unsupported tar entry type: %1").arg(path));
    }
    if (!tree.add(path, {Kind::File, {}, executable}, size, error)) {
        return false;
    }
    QByteArray *metadata = nullptr;
    const auto slash = path.indexOf(QLatin1Char('/'));
    if (slash > 0 && QStringView(path).sliced(slash + 1) == u"plugin.json") {
        if (size > MaxManifestBytes || !manifestRoot.isEmpty()) {
            return fail(error, QStringLiteral("package must have one top-level plugin.json no larger than 64 KiB"));
        }
        manifestRoot = path.left(slash);
        metadata = &json;
    }
    const auto destination = staging.isEmpty() ? QString{} : QDir(staging).filePath(path);
    return readFile(handle, destination, size, metadata, error);
}

bool finalizeStagedTree(const QString &staging, const ArchiveTree &tree, QString *error)
{
    const QDir stage(staging);
    for (auto entry = tree.entries().cbegin(); entry != tree.entries().cend(); ++entry) {
        const auto path = stage.filePath(entry.key());
        if (entry->kind == Kind::Directory && !stage.mkpath(entry.key())) {
            return fail(error, QStringLiteral("cannot create staged directory: %1").arg(entry.key()));
        }
        if (entry->kind == Kind::File) {
            auto mode = QFile::ReadOwner | QFile::WriteOwner | QFile::ReadGroup | QFile::ReadOther;
            if (entry->executable) {
                mode |= QFile::ExeOwner | QFile::ExeGroup | QFile::ExeOther;
            }
            if (!QFile::setPermissions(path, mode)) {
                return fail(error, QStringLiteral("cannot set staged permissions: %1").arg(entry.key()));
            }
        }
    }
    for (auto entry = tree.entries().cbegin(); entry != tree.entries().cend(); ++entry) {
        if (entry->kind == Kind::Link &&
            ::symlink(QFile::encodeName(entry->target).constData(), QFile::encodeName(stage.filePath(entry.key())).constData()) != 0) {
            return fail(error, QStringLiteral("cannot create staged symbolic link: %1").arg(entry.key()));
        }
    }
    return true;
}

} // namespace

bool readPluginPackage(const QString &path, const QString &stagingDirectory,
                       PluginManifest *manifest, QByteArray *json, QString *error)
{
    XzInput input(path);
    if (!input.open(error)) {
        return false;
    }
    std::unique_ptr<archive, decltype(&archive_read_free)> reader(archive_read_new(), archive_read_free);
    if (!reader) {
        return fail(error, QStringLiteral("cannot allocate archive reader"));
    }
    if (archive_read_support_format_tar(reader.get()) != ARCHIVE_OK ||
        archive_read_set_options(reader.get(), "tar:hdrcharset=UTF-8,tar:read_concatenated_archives") != ARCHIVE_OK ||
        archive_read_open(reader.get(), &input, nullptr, XzInput::read, nullptr) != ARCHIVE_OK) {
        return fail(error, archiveError(reader.get()));
    }
    ArchiveTree tree;
    QString manifestRoot;
    json->clear();
    archive_entry *entry = nullptr;
    int status = archive_read_next_header(reader.get(), &entry);
    while (status == ARCHIVE_OK) {
        if (!readEntry(reader.get(), entry, stagingDirectory, tree, manifestRoot, *json, error)) {
            return input.error().isEmpty() ? false : fail(error, input.error());
        }
        status = archive_read_next_header(reader.get(), &entry);
    }
    if (status != ARCHIVE_EOF) {
        return fail(error, input.error().isEmpty() ? archiveError(reader.get()) : input.error());
    }
    if (!input.finish(error)) {
        return false;
    }
    if (manifestRoot.isEmpty()) {
        return fail(error, QStringLiteral("package is missing its top-level plugin.json"));
    }
    if (!parsePluginManifest(*json, manifestRoot, manifest, error)) {
        return false;
    }
    if (manifest->legacy) {
        return fail(error, QStringLiteral(".vepk packages require manifest schema 2"));
    }
    return tree.validate(*manifest, error) &&
        (stagingDirectory.isEmpty() || finalizeStagedTree(stagingDirectory, tree, error));
}

} // namespace vedit::plugins
