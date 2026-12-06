#include "package_archive.h"
#include "package_install.h"

#include <QCoreApplication>
#include <QDir>
#include <QTextStream>

namespace {

using namespace vedit::plugins;

constexpr auto Usage = "Usage: vedit-vepk pack <plugin-dir> <output.vepk>\n"
                       "       vedit-vepk inspect|validate <package.vepk>\n"
                       "       vedit-vepk [--root <absolute-dir>] install|replace <package.vepk>\n"
                       "       vedit-vepk [--root <absolute-dir>] remove <id>\n"
                       "Set VEDIT_VEPK_XZ_PRESET=6..9 to override the pack default (8).\n";

int invalidUsage()
{
    QTextStream(stderr) << Usage;
    return 2;
}

int errorExit(const QString &error)
{
    QTextStream(stderr) << "vedit-vepk: " << error << '\n';
    return 1;
}

} // namespace

int main(int argc, char **argv)
{
    const QCoreApplication app(argc, argv);
    auto args = app.arguments().mid(1);
    if (args == QStringList{QStringLiteral("--help")} || args == QStringList{QStringLiteral("-h")}) {
        QTextStream(stdout) << Usage;
        return 0;
    }
    auto root = defaultInstallRoot();
    bool explicitRoot = false;
    if (args.value(0) == QStringLiteral("--root")) {
        root = args.value(1);
        if (!QDir::isAbsolutePath(root)) {
            return invalidUsage();
        }
        explicitRoot = true;
        args = args.mid(2);
    }

    const auto command = args.value(0);
    QString error;
    if (command == QStringLiteral("pack")) {
        if (explicitRoot || args.size() != 3 || !args[2].endsWith(QStringLiteral(".vepk"))) {
            return invalidUsage();
        }
        int preset = DefaultCompression;
        if (qEnvironmentVariableIsSet("VEDIT_VEPK_XZ_PRESET")) {
            bool ok = false;
            preset = qEnvironmentVariableIntValue("VEDIT_VEPK_XZ_PRESET", &ok);
            if (!ok || preset < 6 || preset > 9) {
                return errorExit(QStringLiteral("VEDIT_VEPK_XZ_PRESET must be an integer from 6 to 9"));
            }
        }
        return packPlugin(args[1], args[2], preset, &error) ? 0 : errorExit(error);
    }
    if (args.size() != 2) {
        return invalidUsage();
    }
    if (command == QStringLiteral("inspect") || command == QStringLiteral("validate")) {
        if (explicitRoot) {
            return invalidUsage();
        }
        PluginManifest manifest;
        QByteArray json;
        if (!readPluginPackage(args[1], {}, &manifest, &json, &error)) {
            return errorExit(error);
        }
        if (command == QStringLiteral("inspect")) {
            if (!json.endsWith('\n')) {
                json.append('\n');
            }
            QTextStream(stdout) << QString::fromUtf8(json);
        }
        return 0;
    }

    InstallAction action;
    if (command == QStringLiteral("install")) {
        action = InstallAction::Install;
    } else if (command == QStringLiteral("replace")) {
        action = InstallAction::Replace;
    } else if (command == QStringLiteral("remove")) {
        action = InstallAction::Remove;
    } else {
        return invalidUsage();
    }
    return mutateInstall(action, root, args[1], !explicitRoot, &error) ? 0 : errorExit(error);
}
