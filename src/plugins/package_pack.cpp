#include "package_archive.h"
#include "archive_io.h"
#include "archive_tree.h"

#include <archive_entry.h>
#include <sys/stat.h>
#include <unistd.h>

#include <QDirIterator>
#include <QFileInfo>
#include <QSaveFile>

#include <memory>

namespace vedit::plugins {
namespace {

using Kind = ArchiveTree::Kind;

bool fail(QString *error, const QString &message)
{
    *error = message;
    return false;
}

QString linkTarget(const QByteArray &nativePath)
{
    QByteArray bytes(4096, Qt::Uninitialized);
    const auto size = ::readlink(nativePath.constData(), bytes.data(), bytes.size());
    if (size < 0 || size >= bytes.size()) {
        return {};
    }
    bytes.resize(size);
    const auto text = QString::fromUtf8(bytes);
    return text.toUtf8() == bytes ? text : QString{};
}

bool collect(const QDir &source, const QString &id, ArchiveTree &tree, QString *error)
{
    if (!tree.add(id, {Kind::Directory, {}, true}, 0, error)) {
        return false;
    }
    QDirIterator files(source.path(), QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot,
                       QDirIterator::Subdirectories);
    while (files.hasNext()) {
        const auto path = files.next();
        const auto member = id + QLatin1Char('/') + source.relativeFilePath(path);
        const auto native = QFile::encodeName(path);
        struct stat info{};
        if (::lstat(native.constData(), &info) != 0) {
            return fail(error, QStringLiteral("cannot stat source entry: %1").arg(path));
        }
        if (S_ISLNK(info.st_mode)) {
            if (!tree.add(member, {Kind::Link, linkTarget(native), false}, 0, error)) {
                return false;
            }
        } else if (S_ISDIR(info.st_mode)) {
            if (!tree.add(member, {Kind::Directory, {}, true}, 0, error)) {
                return false;
            }
        } else if (S_ISREG(info.st_mode)) {
            if (!tree.add(member, {Kind::File, {}, bool(info.st_mode & 0111)}, info.st_size, error)) {
                return false;
            }
        } else {
            return fail(error, QStringLiteral("unsupported source entry type: %1").arg(path));
        }
    }
    return true;
}

la_ssize_t writeArchive(archive *handle, void *context, const void *data, size_t bytes)
{
    auto &output = *static_cast<QSaveFile *>(context);
    const auto result = output.write(static_cast<const char *>(data), bytes);
    if (result != static_cast<qint64>(bytes)) {
        archive_set_error(handle, EIO, "%s", qPrintable(output.errorString()));
        return -1;
    }
    return result;
}

bool writeMember(archive *handle, const QString &name, const ArchiveTree::Entry &item,
                 const QDir &source, const QString &id, QString *error)
{
    std::unique_ptr<archive_entry, decltype(&archive_entry_free)> entry(archive_entry_new(), archive_entry_free);
    if (!entry) {
        return fail(error, QStringLiteral("cannot allocate tar entry"));
    }
    archive_entry_set_pathname_utf8(entry.get(), name.toUtf8().constData());
    archive_entry_set_uid(entry.get(), 0);
    archive_entry_set_gid(entry.get(), 0);
    archive_entry_set_mtime(entry.get(), 0, 0);
    archive_entry_set_size(entry.get(), 0);

    QFile input;
    if (item.kind == Kind::File) {
        input.setFileName(source.filePath(name.mid(id.size() + 1)));
        if (!input.open(QIODevice::ReadOnly)) {
            return fail(error, input.errorString());
        }
        struct stat info{};
        if (::fstat(input.handle(), &info) != 0 || !S_ISREG(info.st_mode) || info.st_size > MaxFileBytes) {
            return fail(error, QStringLiteral("source entry changed type or exceeded size limit: %1").arg(name));
        }
        archive_entry_set_filetype(entry.get(), AE_IFREG);
        archive_entry_set_perm(entry.get(), item.executable ? 0755 : 0644);
        archive_entry_set_size(entry.get(), info.st_size);
    } else if (item.kind == Kind::Directory) {
        archive_entry_set_filetype(entry.get(), AE_IFDIR);
        archive_entry_set_perm(entry.get(), 0755);
    } else {
        archive_entry_set_filetype(entry.get(), AE_IFLNK);
        archive_entry_set_perm(entry.get(), 0777);
        archive_entry_set_symlink_utf8(entry.get(), item.target.toUtf8().constData());
    }
    if (archive_write_header(handle, entry.get()) != ARCHIVE_OK) {
        return fail(error, archiveError(handle));
    }
    qint64 pending = archive_entry_size(entry.get());
    while (pending > 0) {
        const auto buffer = input.read(qMin(pending, qint64{256 * 1024}));
        if (buffer.isEmpty()) {
            return fail(error, QStringLiteral("cannot read source data: %1").arg(name));
        }
        if (archive_write_data(handle, buffer.data(), buffer.size()) != buffer.size()) {
            return fail(error, archiveError(handle));
        }
        pending -= buffer.size();
    }
    return true;
}

} // namespace

bool packPlugin(const QString &source, const QString &output, int compression, QString *error)
{
    const QFileInfo sourceInfo(source);
    const auto canonicalSource = sourceInfo.canonicalFilePath();
    if (!sourceInfo.isDir() || sourceInfo.isSymLink() || canonicalSource.isEmpty()) {
        return fail(error, QStringLiteral("source must be a real directory"));
    }
    const QFileInfo outputInfo(output);
    const auto outputParent = QFileInfo(outputInfo.absolutePath()).canonicalFilePath();
    if (outputParent.isEmpty() || outputInfo.isSymLink() || outputParent == canonicalSource ||
        outputParent.startsWith(canonicalSource + QLatin1Char('/'))) {
        return fail(error, QStringLiteral("output must be outside the source tree in an existing directory"));
    }
    const QDir sourceDir(canonicalSource);
    const QFileInfo metadata(sourceDir.filePath(QStringLiteral("plugin.json")));
    QFile input(metadata.filePath());
    if (!metadata.isFile() || metadata.isSymLink() || !input.open(QIODevice::ReadOnly)) {
        return fail(error, QStringLiteral("plugin.json must be a readable regular file"));
    }
    PluginManifest manifest;
    if (!parsePluginManifest(input.read(MaxManifestBytes + 1), {}, &manifest, error)) {
        return false;
    }
    if (manifest.legacy) {
        return fail(error, QStringLiteral(".vepk packaging requires manifest schema 2"));
    }
    ArchiveTree tree;
    if (!collect(sourceDir, manifest.id, tree, error) || !tree.validate(manifest, error)) {
        return false;
    }

    QSaveFile file(output);
    if (!file.open(QIODevice::WriteOnly)) {
        return fail(error, file.errorString());
    }
    std::unique_ptr<archive, decltype(&archive_write_free)> writer(archive_write_new(), archive_write_free);
    if (!writer) {
        return fail(error, QStringLiteral("cannot allocate archive writer"));
    }
    const auto options = QStringLiteral("xz:compression-level=%1,xz:threads=1").arg(compression).toLatin1();
    if (archive_write_set_format_pax_restricted(writer.get()) != ARCHIVE_OK ||
        archive_write_add_filter_xz(writer.get()) != ARCHIVE_OK ||
        archive_write_set_options(writer.get(), options.constData()) != ARCHIVE_OK ||
        archive_write_set_bytes_per_block(writer.get(), 0) != ARCHIVE_OK ||
        archive_write_open(writer.get(), &file, nullptr, writeArchive, nullptr) != ARCHIVE_OK) {
        return fail(error, archiveError(writer.get()));
    }
    for (auto entry = tree.entries().cbegin(); entry != tree.entries().cend(); ++entry) {
        if (!writeMember(writer.get(), entry.key(), entry.value(), sourceDir, manifest.id, error)) {
            return false;
        }
    }
    if (archive_write_close(writer.get()) != ARCHIVE_OK) {
        return fail(error, archiveError(writer.get()));
    }
    return file.commit() || fail(error, file.errorString());
}

} // namespace vedit::plugins
