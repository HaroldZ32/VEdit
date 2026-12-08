#pragma once

#include <QStringView>

#include <optional>

namespace vedit::editor {

struct DiagnosticIdentifierSpan {
    int start;
    int end;
};

inline std::optional<DiagnosticIdentifierSpan> diagnosticIdentifierSpan(QStringView text,
                                                                        int column)
{
    const auto isIdentifierChar = [](QChar ch) {
        return ch.isLetterOrNumber() || ch == QLatin1Char('_') || ch == QLatin1Char('$');
    };
    if (column < 0 || column >= text.size()) {
        return std::nullopt;
    }
    // Slang may anchor a named-port error at the dot before its name.
    if (text.at(column) == QLatin1Char('.') && column + 1 < text.size()) {
        ++column;
    }
    if (!isIdentifierChar(text.at(column))) {
        return std::nullopt;
    }
    int start = column;
    while (start > 0 && isIdentifierChar(text.at(start - 1))) {
        --start;
    }
    int end = column + 1;
    while (end < text.size() && isIdentifierChar(text.at(end))) {
        ++end;
    }
    return DiagnosticIdentifierSpan{start, end};
}

} // namespace vedit::editor
