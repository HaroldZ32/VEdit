#include "plugin_editor.h"

#include "app_shell.h"
#include "editor_area.h"
#include "plugin_wire.h"

#include <KTextEditor/Document>
#include <KTextEditor/View>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>

namespace vedit::plugins {
namespace {

bool matchesPath(const QString &left, const QString &right)
{
    if (left.isEmpty() || right.isEmpty()) {
        return false;
    }
    if (QDir::cleanPath(left) == QDir::cleanPath(right)) {
        return true;
    }
    const QString canonical = QFileInfo(left).canonicalFilePath();
    return !canonical.isEmpty() && canonical == QFileInfo(right).canonicalFilePath();
}

KTextEditor::View *activeView(const app::ApplicationShell &shell)
{
    const auto *pane = shell.editorArea()->activePane();
    return pane ? qobject_cast<KTextEditor::View *>(pane->editorWidget()) : nullptr;
}

KTextEditor::Cursor position(const QJsonValue &value)
{
    const auto object = value.toObject();
    return {object.value(QStringLiteral("line")).toInt(-1), object.value(QStringLiteral("column")).toInt(-1)};
}

QJsonObject position(const KTextEditor::Cursor &cursor)
{
    return {{QStringLiteral("line"), cursor.line()}, {QStringLiteral("column"), cursor.column()}};
}

bool validPosition(const KTextEditor::Document &document, const KTextEditor::Cursor &cursor)
{
    if (!cursor.isValid() || cursor.line() >= document.lines()) {
        return false;
    }
    const int length = document.lineLength(cursor.line());
    const int column = cursor.column();
    if (column == 0 || column == length) {
        return true;
    }
    if (column > length) {
        return false;
    }
    const QString line = document.line(cursor.line());
    return !(line.at(column - 1).isHighSurrogate() && line.at(column).isLowSurrogate());
}

KTextEditor::Range range(const KTextEditor::Document &document, const QJsonValue &value)
{
    const auto object = value.toObject();
    const auto start = position(object.value(QStringLiteral("start")));
    const auto end = position(object.value(QStringLiteral("end")));
    if (start > end || !validPosition(document, start) || !validPosition(document, end)) {
        return KTextEditor::Range::invalid();
    }
    return {start, end};
}

bool exceedsLength(const KTextEditor::Document &document, const KTextEditor::Range &span, qsizetype limit)
{
    const auto start = span.start();
    const auto end = span.end();
    qsizetype length = static_cast<qsizetype>(end.column()) - start.column();
    for (int line = start.line(); line < end.line() && length <= limit; ++line) {
        length += static_cast<qsizetype>(document.lineLength(line)) + 1;
    }
    return length > limit;
}

void replyWithText(const KTextEditor::Document &document, const KTextEditor::Range &span,
                   QJsonObject result, const PluginServices::Reply &reply, const PluginServices::Reject &reject)
{
    const auto limit = wire::limit(u"frameBytes") - wire::limit(u"editorReplyEnvelopeBytes");
    if (!exceedsLength(document, span, limit)) {
        result.insert(QStringLiteral("text"), document.text(span));
        if (QJsonDocument(result).toJson(QJsonDocument::Compact).size() <= limit) {
            reply(result);
            return;
        }
    }
    reject(-32005, QStringLiteral("Editor text exceeds the response limit; request a smaller range"));
}

void replaceText(KTextEditor::Document &document, const KTextEditor::Range &span, const QJsonObject &params,
                 const PluginServices::Reply &reply, const PluginServices::Reject &reject)
{
    const QString expected = params.value(QStringLiteral("expectedText")).toString();
    if (exceedsLength(document, span, expected.size()) || document.text(span) != expected) {
        reject(-32002, QStringLiteral("Editor text has changed"));
        return;
    }
    const QString replacement = params.value(QStringLiteral("text")).toString();
    if (replacement != expected) {
        if (!document.isReadWrite()) {
            reject(-32001, QStringLiteral("The active editor is read-only"));
            return;
        }
        const KTextEditor::Document::EditingTransaction transaction(&document);
        if (!document.replaceText(span, replacement)) {
            reject(-32001, QStringLiteral("The editor could not replace the requested text"));
            return;
        }
    }
    reply(QJsonValue::Null);
}

bool openExistingTab(app::ApplicationShell &shell, const QString &path, bool navigate,
                     const KTextEditor::Cursor &cursor, const PluginServices::Reject &reject)
{
    auto *area = shell.editorArea();
    auto panes = area->panes();
    if (auto *active = area->activePane()) {
        panes.removeAll(active);
        panes.prepend(active);
    }
    for (auto *pane : panes) {
        for (int tab = 0; tab < pane->tabCount(); ++tab) {
            if (pane->isAuxiliaryTab(tab) || !matchesPath(path, pane->tabFilePath(tab))) {
                continue;
            }
            auto *view = qobject_cast<KTextEditor::View *>(pane->tabEditorWidget(tab));
            if (navigate && (!view || !validPosition(*view->document(), cursor))) {
                reject(-32602, QStringLiteral("Position is outside the editor text or splits a surrogate pair"));
                return true;
            }
            pane->setActiveTab(tab);
            area->setActivePane(pane);
            if (navigate) {
                view->setCursorPosition(cursor);
            }
            return true;
        }
    }
    return false;
}

void openFile(app::ApplicationShell &shell, const QJsonObject &params,
              const PluginServices::Reply &reply, const PluginServices::Reject &reject)
{
    const QString path = params.value(QStringLiteral("path")).toString();
    const bool navigate = params.contains(QStringLiteral("position"));
    const auto cursor = position(params.value(QStringLiteral("position")));
    bool rejected = false;
    if (openExistingTab(shell, path, navigate, cursor, [&](int code, const QString &message) {
            rejected = true;
            reject(code, message);
        })) {
        if (!rejected) {
            reply(QJsonValue::Null);
        }
        return;
    }
    const QFileInfo info(path);
    if (!info.isFile()) {
        reject(-32003, QStringLiteral("The requested path is not an existing regular file"));
        return;
    }
    QString error;
    if (!shell.openPaths({info.canonicalFilePath()}, &error, app::FileOpenMode::OpenOnly)) {
        reject(-32001, error);
        return;
    }
    if (navigate) {
        auto *view = activeView(shell);
        if (!view || !matchesPath(info.canonicalFilePath(), activeEditorPath(shell))) {
            reject(-32001, QStringLiteral("The opened file is no longer active"));
            return;
        }
        if (!validPosition(*view->document(), cursor)) {
            reject(-32602, QStringLiteral("Position is outside the editor text or splits a surrogate pair"));
            return;
        }
        view->setCursorPosition(cursor);
    }
    reply(QJsonValue::Null);
}

} // namespace

QJsonValue nullablePath(const QString &path)
{
    return path.isEmpty() ? QJsonValue(QJsonValue::Null) : QJsonValue(path);
}

QString activeEditorPath(const app::ApplicationShell &shell)
{
    const auto *pane = shell.editorArea()->activePane();
    return pane ? pane->currentFilePath() : QString();
}

bool dispatchEditor(app::ApplicationShell &shell, const QString &method, const QJsonObject &params,
                    const PluginServices::Reply &reply, const PluginServices::Reject &reject)
{
    if (method == QStringLiteral("editor.context")) {
        reply(QJsonObject{{QStringLiteral("projectRoot"), nullablePath(shell.projectRoot())},
                          {QStringLiteral("activePath"), nullablePath(activeEditorPath(shell))}});
        return true;
    }
    if (method == QStringLiteral("editor.open")) {
        openFile(shell, params, reply, reject);
        return true;
    }
    if (method != QStringLiteral("editor.getText") && method != QStringLiteral("editor.replaceText")
        && method != QStringLiteral("editor.getSelection") && method != QStringLiteral("editor.replaceSelection")) {
        return false;
    }
    auto *view = activeView(shell);
    if (!view || !matchesPath(params.value(QStringLiteral("path")).toString(), activeEditorPath(shell))) {
        reject(-32001, QStringLiteral("The requested file is not the active text editor"));
        return true;
    }
    auto &document = *view->document();
    if (method == QStringLiteral("editor.getText") || method == QStringLiteral("editor.replaceText")) {
        const auto span = params.contains(QStringLiteral("range"))
            ? range(document, params.value(QStringLiteral("range"))) : document.documentRange();
        if (!span.isValid()) {
            reject(-32602, QStringLiteral("Invalid UTF-16 editor range"));
        } else if (method == QStringLiteral("editor.getText")) {
            replyWithText(document, span, {}, reply, reject);
        } else {
            replaceText(document, span, params, reply, reject);
        }
        return true;
    }
    const auto selection = view->selectionRange();
    if (view->selection() && view->blockSelection()) {
        reject(-32001, QStringLiteral("Rectangular selections cannot be represented by a linear range"));
    } else if (method == QStringLiteral("editor.getSelection")) {
        if (view->selection()) {
            const QJsonObject span{{QStringLiteral("start"), position(selection.start())},
                                   {QStringLiteral("end"), position(selection.end())}};
            replyWithText(document, selection, {{QStringLiteral("range"), span}}, reply, reject);
        } else {
            reply(QJsonObject{{QStringLiteral("text"), QString()}, {QStringLiteral("range"), QJsonValue::Null}});
        }
    } else if (!view->selection() || selection != range(document, params.value(QStringLiteral("expectedRange")))) {
        reject(-32002, QStringLiteral("Editor selection has changed"));
    } else {
        replaceText(document, selection, params, reply, reject);
    }
    return true;
}

} // namespace vedit::plugins
