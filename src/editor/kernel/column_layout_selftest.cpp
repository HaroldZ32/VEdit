#include "ktexteditor_provider.h"
#include "../../common/runtime_init.h"

#include <KConfigGroup>
#include <KSharedConfig>
#include <KTextEditor/Cursor>
#include <KTextEditor/Document>
#include <KTextEditor/View>

#include <QApplication>
#include <QFile>
#include <QFontDatabase>
#include <QFontInfo>
#include <QGlyphRun>
#include <QTemporaryDir>
#include <QTextLayout>

#include <cstdio>
#include <memory>

namespace {

int checks = 0;
int failures = 0;

void check(const char *name, bool ok, const QString &detail = QString())
{
    ++checks;
    if (!ok) {
        ++failures;
    }
    std::printf("CHECK editcore.columns.%s %s%s%s\n", name, ok ? "PASS" : "FAIL",
                detail.isEmpty() ? "" : " ", qPrintable(detail));
}

void checkGeometry(KTextEditor::View *view, const QString &theme)
{
    check("theme", view->theme().name() == theme);
    check("explicit-wrap", view->configValue(QStringLiteral("dynamic-word-wrap")).toBool());
    const QFontInfo font(view->configValue(QStringLiteral("font")).value<QFont>());
    check("fixed-pitch", font.fixedPitch(), font.family());

    view->resize(460, 350);
    view->show();
    QCoreApplication::processEvents();
    const auto x = [view](int line, int column) {
        return view->cursorToCoordinate(KTextEditor::Cursor(line, column)).x();
    };
    const int narrow = x(1, 18);
    const int wide = x(2, 18);
    check("same-ascii-column", narrow >= 0 && narrow == wide,
          QStringLiteral("narrow=%1 wide=%2").arg(narrow).arg(wide));
    check("odd-indent", x(1, 3) >= 0 && x(3, 5) > x(4, 4) && x(4, 4) > x(1, 3));
    check("tab-equivalent", x(4, 4) >= 0 && x(4, 4) == x(5, 1));
    check("mixed-equivalent", x(6, 5) >= 0 && x(6, 5) == x(7, 3));
    const QPoint firstToken = view->cursorToCoordinate(KTextEditor::Cursor(8, 5));
    QPoint continuation(-1, -1);
    for (int column = 6; column < view->document()->lineLength(8); ++column) {
        const QPoint point = view->cursorToCoordinate(KTextEditor::Cursor(8, column));
        if (point.y() > firstToken.y()) {
            continuation = point;
            break;
        }
    }
    check("wrap-keeps-indent", firstToken.x() >= 0 && firstToken.y() >= 0
              && continuation.y() > firstToken.y() && continuation.x() == firstToken.x(),
          QStringLiteral("first=(%1,%2) continuation=(%3,%4)")
              .arg(firstToken.x()).arg(firstToken.y()).arg(continuation.x()).arg(continuation.y()));
}

void checkProviderColumnLayout(const QStringList &arguments)
{
    QTemporaryDir scratch;
    check("scratch", scratch.isValid());
    if (!scratch.isValid()) {
        return;
    }
    const QString path = scratch.filePath(QStringLiteral("columns.sv"));
    const QByteArray contents = QByteArrayLiteral(
        "module columns;\n   logic iiiii;   // marker\n   logic WWWWW;   // marker\n"
        "     logic odd_indent;\n    logic tab_equal;\n\tlogic tab_equal;\n"
        "     logic mixed_equal;\n \t logic mixed_equal;\n"
        "     assign continuation = value_with_a_long_name + another_long_name + yet_another_name;\n"
        "endmodule\n");
    QFile fixture(path);
    const bool written = fixture.open(QIODevice::WriteOnly) && fixture.write(contents) == contents.size();
    fixture.close();
    check("fixture", written);
    if (!written) {
        return;
    }

    const auto config = KSharedConfig::openConfig();
    const KConfigGroup viewConfig(config, QStringLiteral("KTextEditor View"));
    const KConfigGroup rendererConfig(config, QStringLiteral("KTextEditor Renderer"));
    const int alignment = viewConfig.readEntry("Dynamic Word Wrap Align Indent", 0);
    check("profile-wrap-settings", viewConfig.hasKey("Dynamic Word Wrap") && alignment > 0,
          QStringLiteral("continuation-alignment=%1").arg(alignment));
    const bool explicitFont = rendererConfig.hasKey("Text Font");
    QFont preferredFont = rendererConfig.readEntry("Text Font", QFont());
    const bool explicitMonospace = explicitFont && QFontInfo(preferredFont).fixedPitch();
    if (arguments.contains(QStringLiteral("--clean-font"))) {
        check("no-stored-font", !explicitFont);
    }
    if (arguments.contains(QStringLiteral("--stored-proportional-font"))) {
        check("stored-proportional-font", explicitFont && !explicitMonospace,
              QFontInfo(preferredFont).family());
    }
    if (!explicitFont) {
        preferredFont = QFontDatabase::systemFont(QFontDatabase::GeneralFont);
        preferredFont.setPointSize(13);
    }

    vedit::editor::EditCoreProvider provider;
    std::unique_ptr<QWidget> widget(provider.createEditor(nullptr));
    auto *view = vedit::editor::viewFor(widget.get());
    check("view", view != nullptr);
    if (view == nullptr) {
        return;
    }
    const QString theme = QStringLiteral("Breeze Dark");
    const QString fontKey = QStringLiteral("font");
    const QString wrapKey = QStringLiteral("dynamic-word-wrap");
    const bool initialWrap = view->configValue(wrapKey).toBool();
    check("initial-wrap", initialWrap == viewConfig.readEntry("Dynamic Word Wrap", false),
          QStringLiteral("enabled=%1").arg(initialWrap));
    provider.applySyntaxTheme(theme);
    if (!explicitFont) {
        view->setConfigValue(fontKey, preferredFont);
    }
    view->setConfigValue(wrapKey, true);
    QString error;
    check("open", provider.openFile(widget.get(), path, &error), error);
    view->document()->setConfigValue(QStringLiteral("tab-width"), 4);
    const QFont openedFont = view->configValue(fontKey).value<QFont>();
    check("opened-font-fixed-pitch", QFontInfo(openedFont).fixedPitch());
    if (explicitMonospace) {
        check("explicit-monospaced-font", openedFont.family() == preferredFont.family());
    }
    check("editor-font-size", openedFont.pointSizeF() == preferredFont.pointSizeF()
              && openedFont.pixelSize() == preferredFont.pixelSize(),
          QStringLiteral("points=%1 pixels=%2").arg(openedFont.pointSizeF()).arg(openedFont.pixelSize()));

    QFont runtimeFont = openedFont;
    for (const auto &family : {QStringLiteral("Liberation Mono"), QStringLiteral("DejaVu Sans Mono")}) {
        const QFontInfo candidate{QFont(family)};
        if (candidate.fixedPitch() && candidate.family() != QFontInfo(openedFont).family()) {
            runtimeFont.setFamily(family);
            break;
        }
    }
    runtimeFont.setPointSizeF(openedFont.pointSizeF() == 15.5 ? 16.5 : 15.5);
    view->setConfigValue(fontKey, runtimeFont);
    const QFont sourceFont = view->configValue(fontKey).value<QFont>();
    check("runtime-font-applied", QFontInfo(sourceFont).family() == QFontInfo(runtimeFont).family()
              && sourceFont.pointSizeF() == runtimeFont.pointSizeF());
    std::unique_ptr<QWidget> split(provider.createEditorForExistingDocument(widget.get(), nullptr));
    auto *splitView = vedit::editor::viewFor(split.get());
    check("split-shares-buffer", splitView && splitView->document() == view->document());
    if (splitView == nullptr) {
        return;
    }
    const QFont splitFont = splitView->configValue(fontKey).value<QFont>();
    check("split-inherits-font-family", QFontInfo(splitFont).family() == QFontInfo(sourceFont).family(),
          QStringLiteral("source=%1 child=%2").arg(QFontInfo(sourceFont).family(), QFontInfo(splitFont).family()));
    check("split-inherits-font-size", splitFont.pointSizeF() == sourceFont.pointSizeF(),
          QStringLiteral("source=%1 child=%2").arg(sourceFont.pointSizeF()).arg(splitFont.pointSizeF()));

    QFont proportionalFont(QStringLiteral("DejaVu Sans"));
    proportionalFont.setPixelSize(21);
    view->setConfigValue(fontKey, proportionalFont);
    std::unique_ptr<QWidget> fallbackSplit(provider.createEditorForExistingDocument(widget.get(), nullptr));
    auto *fallbackView = vedit::editor::viewFor(fallbackSplit.get());
    check("split-leaves-proportional-source",
          !QFontInfo(view->configValue(fontKey).value<QFont>()).fixedPitch());
    check("split-fallback-shares-buffer", fallbackView && fallbackView->document() == view->document());
    if (fallbackView == nullptr) {
        return;
    }
    check("split-fallback-font-size", fallbackView->configValue(fontKey).value<QFont>().pixelSize() == proportionalFont.pixelSize());
    view->setConfigValue(fontKey, openedFont);

    for (auto *editor : {view, splitView, fallbackView}) {
        checkGeometry(editor, theme);
    }
    check("buffer-unchanged", !view->document()->isModified()
              && view->document()->text().toUtf8() == contents
              && fixture.open(QIODevice::ReadOnly) && fixture.readAll() == contents);
}

void checkCodeFontPreference()
{
    const QStringList families = QFontDatabase::families();
    QString family;
    for (const QString &candidate : families) {
        if (QFontDatabase::isFixedPitch(candidate)) {
            family = candidate;
            break;
        }
    }
    check("preference-installed-font", !family.isEmpty(), family);
    if (family.isEmpty()) {
        return;
    }
    const QString fontKey = QStringLiteral("font");
    QTemporaryDir scratch;
    QFile fixture(scratch.filePath(QStringLiteral("font.v")));
    const QByteArray text = QStringLiteral("module iiiii; // 汉字\nmodule WWWWW; // 汉字\nendmodule\n").toUtf8();
    const bool written = scratch.isValid() && fixture.open(QIODevice::WriteOnly)
        && fixture.write(text) == text.size();
    fixture.close();
    check("preference-fixture", written);
    if (!written) {
        return;
    }

    vedit::editor::EditCoreProvider provider;
    std::unique_ptr<QWidget> editor(provider.createEditor(nullptr));
    const QString path = fixture.fileName();
    QString error;
    check("preference-editor-open", provider.openFile(editor.get(), path, &error), error);
    const vedit::app::ComparisonEditorInput writable{path, path, path, false};
    const vedit::app::ComparisonEditorInput snapshot{QString(), path, path, true};
    std::unique_ptr<QWidget> left(provider.createComparisonEditor(editor.get(), nullptr, writable, &error));
    std::unique_ptr<QWidget> right(provider.createComparisonEditor(nullptr, nullptr, snapshot, &error));
    auto *leftView = vedit::editor::viewFor(left.get());
    auto *rightView = vedit::editor::viewFor(right.get());
    check("preference-comparison-open", leftView && rightView, error);
    if (!leftView || !rightView) {
        return;
    }

    const auto fontFor = [&fontKey](QWidget *widget) {
        return vedit::editor::viewFor(widget)->configValue(fontKey).value<QFont>();
    };
    const auto matches = [&fontFor, &family](QWidget *widget, int pointSize) {
        const QFont font = fontFor(widget);
        const QFontInfo info(font);
        return font.family() == family && info.fixedPitch() && font.pointSize() == pointSize;
    };
    const QFont originalFont = fontFor(editor.get());
    provider.applyCodeFont({family, 18});
    check("preference-existing-views", matches(editor.get(), 18)
              && matches(left.get(), 18) && matches(right.get(), 18));

    for (auto *view : {leftView, rightView}) {
        view->resize(640, 350);
        view->show();
    }
    QCoreApplication::processEvents();
    const auto leftNarrow = leftView->cursorToCoordinate(KTextEditor::Cursor(0, 12));
    const auto leftWide = leftView->cursorToCoordinate(KTextEditor::Cursor(1, 12));
    const auto rightWide = rightView->cursorToCoordinate(KTextEditor::Cursor(1, 12));
    check("preference-native-coordinates", leftNarrow.x() >= 0 && leftNarrow.x() == leftWide.x()
              && leftWide == rightWide);
    const int endColumn = leftView->document()->lineLength(1);
    check("preference-cjk-columns", leftView->cursorToCoordinate({1, endColumn})
              == rightView->cursorToCoordinate({1, endColumn}));

    if (QFontDatabase::families(QFontDatabase::SimplifiedChinese).isEmpty()) {
        std::printf("SKIP editcore.columns.preference-cjk-font no installed Simplified Chinese font\n");
    } else {
        QTextLayout layout(QStringLiteral("汉字"), fontFor(left.get()));
        layout.beginLayout();
        layout.createLine();
        layout.endLayout();
        qsizetype renderedGlyphs = 0;
        for (const QGlyphRun &run : layout.glyphRuns()) {
            for (const auto glyph : run.glyphIndexes()) {
                renderedGlyphs += glyph != 0 ? 1 : 0;
            }
        }
        check("preference-cjk-font", renderedGlyphs == 2);
    }

    vedit::editor::EditCoreProvider anotherProvider;
    std::unique_ptr<QWidget> newEditor(anotherProvider.createEditor(nullptr));
    std::unique_ptr<QWidget> newComparison(anotherProvider.createComparisonEditor(nullptr, nullptr, snapshot, &error));
    check("preference-new-provider", newComparison && matches(newEditor.get(), 18)
              && matches(newComparison.get(), 18), error);
    anotherProvider.applyCodeFont({QStringLiteral("DejaVu Sans"), 20});
    check("preference-proportional-fallback", QFontInfo(fontFor(editor.get())).fixedPitch()
              && fontFor(editor.get()).family() == originalFont.family()
              && fontFor(editor.get()).pointSize() == 20);
    anotherProvider.applyCodeFont({});
    check("preference-restored", fontFor(editor.get()) == originalFont
              && fontFor(left.get()) == fontFor(right.get()));
}

} // namespace

int main(int argc, char **argv)
{
    vedit_runtime_init();
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("vedit-editor-column-layout-test"));
    checkProviderColumnLayout(QCoreApplication::arguments());
    checkCodeFontPreference();
    std::printf("EDITOR-COLUMN-LAYOUT-SELFTEST ok=%d checks=%d failures=%d\n",
                failures == 0 ? 1 : 0, checks, failures);
    return failures == 0 ? 0 : 1;
}
