#include "search_jump_target.h"

#include "app_shell.h"
#include "editor_area.h"

#include "jump/jump_registry.h"

#if defined(VEDIT_SEARCH_HAVE_EDITOR_CORE)
#include "kernel/ktexteditor_provider.h"

#include <KTextEditor/Attribute>
#include <KTextEditor/Cursor>
#include <KTextEditor/Document>
#include <KTextEditor/InlineNoteProvider>
#include <KTextEditor/MovingRange>
#include <KTextEditor/View>
#include <KSyntaxHighlighting/Theme>

#include <QPainter>

#include <memory>
#endif

#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QStatusBar>
#include <QString>
#include <QCoreApplication>
#include <QTimer>
#include <QVariant>

namespace vedit::workspace::search {

#if defined(VEDIT_SEARCH_HAVE_EDITOR_CORE)
namespace {

int zeroBasedColumn(KTextEditor::Document *document, int line, int column, bool scalarColumns)
{
    if (!scalarColumns) {
        return qBound(0, column - 1, document->lineLength(line));
    }
    const QString text = document->line(line);
    qsizetype offset = 0;
    for (int remaining = column - 1; remaining > 0 && offset < text.size(); --remaining) {
        if (text.at(offset).isHighSurrogate() && offset + 1 < text.size()
            && text.at(offset + 1).isLowSurrogate()) {
            ++offset;
        }
        ++offset;
    }
    return static_cast<int>(offset);
}

struct HighlightRange {
    KTextEditor::Range range;
    bool wholeLine;
};

HighlightRange highlightRange(KTextEditor::Document *document, KTextEditor::Cursor target,
                              jump::JumpHighlight highlight)
{
    const int line = target.line();
    if (highlight.kind == jump::JumpHighlight::Kind::Range && highlight.endLine > 0
        && highlight.endLine <= document->lines() && highlight.endColumn > 0) {
        const int endLine = highlight.endLine - 1;
        const KTextEditor::Cursor end(
            endLine, zeroBasedColumn(document, endLine, highlight.endColumn, highlight.scalarColumns));
        if (target < end) {
            return {{target, end}, false};
        }
    }
    if (highlight.kind != jump::JumpHighlight::Kind::Line) {
        const QString text = document->line(line);
        const auto isWord = [](QChar character) {
            return character.isLetterOrNumber() || character.isMark()
                || character == QLatin1Char('_') || character == QLatin1Char('$');
        };
        int start = target.column();
        int end = start;
        if (start < text.size() && isWord(text.at(start))) {
            while (start > 0 && isWord(text.at(start - 1))) {
                --start;
            }
            while (end < text.size() && isWord(text.at(end))) {
                ++end;
            }
            return {{line, start, line, end}, false};
        }
    }
    const KTextEditor::Cursor end = line + 1 < document->lines()
        ? KTextEditor::Cursor(line + 1, 0)
        : KTextEditor::Cursor(line, document->lineLength(line));
    return {{KTextEditor::Cursor(line, 0), end}, true};
}

QColor jumpHighlightColor(const KTextEditor::View *view)
{
    return QColor::fromRgba(view->theme().editorColor(KSyntaxHighlighting::Theme::SearchHighlight));
}

class JumpMarker final : public KTextEditor::InlineNoteProvider {
public:
    JumpMarker(KTextEditor::View *view, const HighlightRange &highlight)
    {
        setParent(view);
        setObjectName(QStringLiteral("source-jump-highlight"));
        const auto &bounds = highlight.range;
        setProperty("targetRange", QVariantList{bounds.start().line(), bounds.start().column(),
                                                bounds.end().line(), bounds.end().column()});
        setProperty("wholeLine", highlight.wholeLine);

        auto *document = view->document();
        if (bounds.isEmpty()) {
            // Empty final lines have no text or newline for a moving range to paint.
            emptyLine_ = bounds.start().line();
            view->registerInlineNoteProvider(this);
        } else {
            range_.reset(document->newMovingRange(bounds));
            auto attribute = KTextEditor::Attribute::Ptr(new KTextEditor::Attribute);
            attribute->setBackground(jumpHighlightColor(view));
            attribute->setBackgroundFillWhitespace(highlight.wholeLine);
            range_->setView(view);
            range_->setAttributeOnlyForViews(true);
            range_->setRange(bounds, attribute, -10);
        }
        connect(document, &KTextEditor::Document::aboutToInvalidateMovingInterfaceContent,
                this, [this] { dismiss(); });
        connect(document, &KTextEditor::Document::textChanged, this, [this] { dismiss(); });
        connect(document, &QObject::destroyed, this, [this] {
            static_cast<void>(range_.release());
            deleteLater();
        });
        connect(view, &KTextEditor::View::cursorPositionChanged, this, [this] { dismiss(); });
        QTimer::singleShot(3500, this, [this] { dismiss(); });
    }

    ~JumpMarker() override { clearHighlight(); }

    QList<int> inlineNotes(int line) const override
    {
        return emptyLine_ >= 0 && line == emptyLine_ ? QList<int>{1} : QList<int>{};
    }

    QSize inlineNoteSize(const KTextEditor::InlineNote &note) const override
    {
        return {4 * note.lineHeight(), note.lineHeight()};
    }

    void paintInlineNote(const KTextEditor::InlineNote &note, QPainter &painter,
                         Qt::LayoutDirection) const override
    {
        painter.fillRect(QRect(QPoint(), inlineNoteSize(note)).adjusted(0, 1, 0, -1),
                         jumpHighlightColor(note.view()));
    }

private:
    void clearHighlight()
    {
        range_.reset();
        if (emptyLine_ >= 0) {
            emptyLine_ = -1;
            // When the parent destroys its children, the native view is already gone.
            if (auto *view = qobject_cast<KTextEditor::View *>(parent())) {
                view->unregisterInlineNoteProvider(this);
            }
        }
    }

    void dismiss()
    {
        clearHighlight();
        deleteLater();
    }

    std::unique_ptr<KTextEditor::MovingRange> range_;
    int emptyLine_ = -1;
};

} // namespace
#endif

EditorJumpTarget::EditorJumpTarget(vedit::app::ApplicationShell *shell)
    : QObject(shell)
    , shell_(shell)
{
}

EditorJumpTarget::~EditorJumpTarget()
{
    // The registry never owns the target; drop this one before it dies (the
    // registry's QObject weak guard would also do it, this is the explicit half).
    vedit::workspace::jump::clearTargetIf(this);
}

bool EditorJumpTarget::jumpTo(const QString &filePath, int line, int column)
{
    return jumpTo(filePath, line, column, {});
}

bool EditorJumpTarget::jumpTo(const QString &filePath, int line, int column,
                              jump::JumpHighlight highlight)
{
    lastFilePath_ = filePath;
    lastLine_ = line;
    lastColumn_ = column;
    lastJumpSucceeded_ = false;
    lastError_.clear();

    const auto fail = [this](const QString &message) {
        lastError_ = message;
        qWarning("search: jump failed: %s", qPrintable(message));
        if (shell_ != nullptr && shell_->statusBar() != nullptr) {
            shell_->statusBar()->showMessage(message, 5000);
        }
        return false;
    };

    if (shell_ == nullptr) {
        return fail(QStringLiteral("no application shell"));
    }
    if (filePath.isEmpty() || line < 1 || column < 1) {
        return fail(QStringLiteral("invalid jump request: '%1' %2:%3 (1-based positions)")
                        .arg(filePath)
                        .arg(line)
                        .arg(column));
    }

#if !defined(VEDIT_SEARCH_HAVE_EDITOR_CORE)
    Q_UNUSED(highlight);
    // No edit-core lane in this build means no provider that can place a cursor
    // in the product editor; report it instead of growing a second open/aspect
    // path for the demo widget.
    return fail(
        QStringLiteral("no edit-core provider: the jump needs the KTextEditor editor lane"));
#else
    vedit::app::EditorPane *pane =
        shell_->editorArea() != nullptr ? shell_->editorArea()->activePane() : nullptr;
    if (pane == nullptr) {
        return fail(QStringLiteral("the shell has no active editor pane"));
    }

    // ONE open seam (regression T69): EditorPane::openFile() dispatches to the
    // installed EditorProvider (KTextEditor in the product, the demo editor in a
    // provider-less build). Casting the pane widget to QPlainTextEdit here is
    // what made a result click silently do nothing in the real product after
    // the editor lane replaced the demo widget with KTextEditor::View.
    //
    // RM-4 hardening: the panels pass a catalog path VERBATIM. A catalog path
    // can name the file relative to the tool's own working directory (the module
    // THE PATH RULE (documented in src/workspace/jump/README.md):
    //   * an ABSOLUTE path is opened AS GIVEN. It may live outside the workspace
    //     on purpose - a filelist can name files above the opened folder - so it
    //     is never re-rooted and never rejected for being outside;
    //   * a RELATIVE path is resolved against the workspace root (never the
    //     process working directory: an AppImage started from a file manager
    //     runs in $HOME). A producer is expected to hand over absolute paths;
    //     this resolution is the one recovery for a producer that does not.
    // A path that exists under neither reading is REFUSED, and the refusal says
    // which rule was applied so the mismatch is diagnosable.
    QString requested = filePath;
    QString pathRule;
    {
        const QFileInfo given(filePath);
        const QString root = shell_->projectRoot();
        if (given.isAbsolute()) {
            pathRule = QCoreApplication::translate(
                "VEdit", "absolute path opened as given; files outside the workspace are allowed");
        } else if (!root.isEmpty()) {
            const QString underRoot = QDir(root).absoluteFilePath(filePath);
            if (QFileInfo(underRoot).isFile()) {
                qWarning("search: jump path '%s' is relative; resolved '%s' under the workspace "
                         "root",
                         qPrintable(filePath), qPrintable(underRoot));
                requested = underRoot;
                pathRule = QCoreApplication::translate(
                    "VEdit", "relative path resolved under the workspace root");
            } else {
                pathRule = QCoreApplication::translate(
                    "VEdit", "relative path, not found under the workspace root");
            }
        } else {
            pathRule = QCoreApplication::translate(
                "VEdit", "relative path and the workspace root is unknown");
        }
    }
    QString openError;
    if (!pane->openFile(requested, &openError)) {
        QString message =
            openError.isEmpty()
                ? QCoreApplication::translate("VEdit", "cannot open %1").arg(requested)
                : openError;
        // WHAT failed is in `message`; the rule and the workspace root say WHY
        // the request looked like that, so a refusal that only says "not a
        // regular file" is never the end of the story.
        const QString root = shell_->projectRoot();
        message += QStringLiteral(" [%1").arg(pathRule);
        if (!root.isEmpty()) {
            message += QStringLiteral("; workspace root: %1").arg(root);
        }
        message += QLatin1Char(']');
        return fail(message);
    }

    KTextEditor::View *view = vedit::editor::viewFor(pane->editorWidget());
    KTextEditor::Document *document = view != nullptr ? view->document() : nullptr;
    if (view == nullptr || document == nullptr) {
        return fail(QStringLiteral("the active editor pane is not a KTextEditor view "
                                   "(the edit-core provider is not installed)"));
    }

    const int lineCount = document->lines();
    if (lineCount <= 0) {
        return fail(QStringLiteral("the opened document has no lines"));
    }
    const int targetLine = qBound(1, line, lineCount);
    const int targetColumn = zeroBasedColumn(document, targetLine - 1, column,
                                             highlight.scalarColumns) + 1;
    const KTextEditor::Cursor target(targetLine - 1, targetColumn - 1);
    if (!view->setCursorPosition(target)) {
        return fail(QCoreApplication::translate("VEdit", "setCursorPosition(%1:%2) failed")
                        .arg(targetLine)
                        .arg(targetColumn));
    }
    // KTextEditor 6.24's public View interface has no centerCursor() (that is a
    // QPlainTextEdit/Kate-private API); setScrollPosition(cursor) is the public
    // "scroll so the cursor is visible" counterpart (since 5.33).
    view->setScrollPosition(target);
    const KTextEditor::Cursor actual = view->cursorPosition();
    if (actual.line() != target.line() || actual.column() != target.column()) {
        return fail(QStringLiteral("the cursor landed at %1:%2 instead of %3:%4")
                        .arg(actual.line() + 1)
                        .arg(actual.column() + 1)
                        .arg(targetLine)
                        .arg(targetColumn));
    }

    view->window()->activateWindow();
    view->setFocus(Qt::OtherFocusReason);
    delete jumpMarker_.data();
    jumpMarker_ = new JumpMarker(view, highlightRange(document, target, highlight));
    shell_->statusBar()->showMessage(
        QCoreApplication::translate("VEdit", "Opened %1 line %2").arg(requested).arg(targetLine),
        5000);
    lastJumpSucceeded_ = true;
    qInfo("search: jump opened '%s' line=%d column=%d (cursor=%d:%d)", qPrintable(requested),
          targetLine, targetColumn, actual.line() + 1, actual.column() + 1);
    return true;
#endif
}

vedit::app::ApplicationShell *EditorJumpTarget::shell() const
{
    return shell_;
}

bool EditorJumpTarget::lastJumpSucceeded() const
{
    return lastJumpSucceeded_;
}

QString EditorJumpTarget::lastError() const
{
    return lastError_;
}

QString EditorJumpTarget::lastFilePath() const
{
    return lastFilePath_;
}

int EditorJumpTarget::lastLine() const
{
    return lastLine_;
}

int EditorJumpTarget::lastColumn() const
{
    return lastColumn_;
}

} // namespace vedit::workspace::search
