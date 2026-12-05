#pragma once

#include <archive.h>
#include <QFile>

namespace vedit::plugins {

inline QString archiveError(archive *handle)
{
    const auto *message = archive_error_string(handle);
    return message ? QString::fromUtf8(message) : QStringLiteral("archive operation failed");
}

} // namespace vedit::plugins
