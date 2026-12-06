#pragma once

#include "package_manifest.h"

namespace vedit::plugins {

inline constexpr int DefaultCompression = 8;

bool packPlugin(const QString &source, const QString &output, int compression, QString *error);
bool readPluginPackage(const QString &archive, const QString &stagingDirectory,
                       PluginManifest *manifest, QByteArray *json, QString *error);

} // namespace vedit::plugins
