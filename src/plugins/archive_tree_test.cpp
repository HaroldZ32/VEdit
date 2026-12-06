#include "archive_tree.h"

#include <cstdio>

using vedit::plugins::ArchiveTree;

int main()
{
    const QString component(249, QLatin1Char('x'));
    const QString suffix = (QLatin1Char('/') + component).repeated(16);
    const auto path = [&](qsizetype index) {
        return QStringLiteral("test/%1").arg(index, 6, 10, QLatin1Char('0')) + suffix;
    };
    constexpr qsizetype limit = 32 * 1024 * 1024;
    const auto fittingEntries = limit / path(0).size();
    ArchiveTree tree;
    QString error;
    for (qsizetype index = 0; index < fittingEntries; ++index) {
        if (!tree.add(path(index), {ArchiveTree::Kind::Directory, {}, true}, 0, &error)) {
            std::fputs("archive tree rejected a path within the character limit\n", stderr);
            return 1;
        }
    }
    if (tree.add(path(fittingEntries), {ArchiveTree::Kind::Directory, {}, true}, 0, &error)) {
        std::fputs("archive tree accepted paths over the cumulative character limit\n", stderr);
        return 1;
    }
    return 0;
}
