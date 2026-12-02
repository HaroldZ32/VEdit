#pragma once

#include <QString>

namespace vedit::app {

struct EditorFont {
    static constexpr int minPointSize = 6;
    static constexpr int maxPointSize = 72;

    QString family; // Empty keeps the editor's default family.
    int pointSize = 0; // Zero keeps the editor's default size.

    bool operator==(const EditorFont &) const = default;
};

} // namespace vedit::app
