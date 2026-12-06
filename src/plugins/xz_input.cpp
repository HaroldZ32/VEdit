#include "xz_input.h"
#include "archive_tree.h"

#include <QFileInfo>

#include <algorithm>
#include <cerrno>

namespace vedit::plugins {

XzInput::~XzInput()
{
    lzma_end(&stream_);
}

bool XzInput::open(QString *error)
{
    if (!QFileInfo(file_.fileName()).isFile() || !file_.open(QIODevice::ReadOnly)) {
        *error = QStringLiteral("cannot open package %1: %2").arg(file_.fileName(), file_.errorString());
        return false;
    }
    constexpr uint64_t memoryLimit = 128ULL * 1024 * 1024;
    if (lzma_stream_decoder(&stream_, memoryLimit, LZMA_TELL_NO_CHECK | LZMA_TELL_UNSUPPORTED_CHECK) != LZMA_OK) {
        *error = QStringLiteral("cannot initialize XZ decoder");
        return false;
    }
    return true;
}

qsizetype XzInput::next()
{
    while (!ended_ && error_.isEmpty()) {
        if (stream_.avail_in == 0 && !endOfFile_) {
            const auto count = file_.read(reinterpret_cast<char *>(input_.data()), input_.size());
            if (count < 0) {
                error_ = file_.errorString();
                break;
            }
            endOfFile_ = count == 0;
            stream_.next_in = input_.data();
            stream_.avail_in = count;
        }
        stream_.next_out = output_.data();
        stream_.avail_out = output_.size();
        const auto status = lzma_code(&stream_, endOfFile_ ? LZMA_FINISH : LZMA_RUN);
        if (status == LZMA_STREAM_END) {
            if (stream_.avail_in != 0 || !file_.atEnd()) {
                error_ = QStringLiteral("trailing bytes after the XZ stream");
                break;
            }
            ended_ = true;
        } else if (status != LZMA_OK) {
            error_ = QStringLiteral("invalid or truncated XZ stream, missing checksum, or decoder limit exceeded (code %1)")
                .arg(static_cast<int>(status));
            break;
        }
        const auto size = static_cast<qsizetype>(output_.size() - stream_.avail_out);
        total_ += size;
        constexpr qint64 tarOverhead = 256LL * 1024 * 1024;
        if (total_ > MaxPackageBytes + tarOverhead) {
            error_ = QStringLiteral("uncompressed tar size limit exceeded");
            break;
        }
        if (size > 0) {
            return size;
        }
    }
    return error_.isEmpty() ? 0 : -1;
}

la_ssize_t XzInput::read(archive *handle, void *userData, const void **buffer)
{
    auto &self = *static_cast<XzInput *>(userData);
    const auto size = self.next();
    if (size < 0) {
        archive_set_error(handle, EINVAL, "%s", qPrintable(self.error_));
        return -1;
    }
    *buffer = self.output_.data();
    return size;
}

bool XzInput::finish(QString *error)
{
    for (auto size = next(); size > 0; size = next()) {
        if (std::any_of(output_.begin(), output_.begin() + size, [](uint8_t byte) { return byte != 0; })) {
            error_ = QStringLiteral("trailing data after tar terminator");
            break;
        }
    }
    *error = error_;
    return ended_ && error_.isEmpty();
}

} // namespace vedit::plugins
