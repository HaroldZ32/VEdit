#pragma once

#include "archive_io.h"

#include <lzma.h>

#include <array>

namespace vedit::plugins {

class XzInput {
public:
    explicit XzInput(const QString &path) : file_(path) {}
    ~XzInput();
    XzInput(const XzInput &) = delete;
    XzInput &operator=(const XzInput &) = delete;

    bool open(QString *error);
    bool finish(QString *error);
    const QString &error() const { return error_; }
    static la_ssize_t read(archive *handle, void *userData, const void **buffer);

private:
    qsizetype next();

    QFile file_;
    lzma_stream stream_ = LZMA_STREAM_INIT;
    std::array<uint8_t, 64 * 1024> input_{};
    std::array<uint8_t, 64 * 1024> output_{};
    QString error_;
    qint64 total_ = 0;
    bool ended_ = false;
    bool endOfFile_ = false;
};

} // namespace vedit::plugins
