#include "distant_identifier_completion.h"

#include <KTextEditor/CodeCompletionModel>
#include <KTextEditor/CodeCompletionModelControllerInterface>
#include <KTextEditor/Document>
#include <KTextEditor/View>

#include <QElapsedTimer>
#include <QIcon>
#include <QPointer>
#include <QSet>
#include <QTimer>

#include <algorithm>
#include <map>
#include <set>
#include <utility>
#include <vector>

namespace vedit::editor {
namespace {
using namespace Qt::StringLiterals;
using KTextEditor::Cursor;
using KTextEditor::Document;
using KTextEditor::Range;
using KTextEditor::View;

constexpr int kKateWordRadius = 10000; // KTextEditor 6.24 KateWordCompletionModel::allMatches
constexpr int kLinesPerSlice = 256;
constexpr int kMaxItems = 100;

bool isIdentifierStart(QChar c)
{
    const auto ch = c.unicode();
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_';
}

bool isIdentifierPart(QChar c)
{
    return isIdentifierStart(c) || (c >= u'0' && c <= u'9') || c == u'$';
}

QSet<QString> identifiers(QStringView line)
{
    QSet<QString> words;
    for (qsizetype begin = 0; begin < line.size();) {
        if (!isIdentifierPart(line.at(begin))) {
            ++begin;
            continue;
        }
        qsizetype end = begin + 1;
        while (end < line.size() && isIdentifierPart(line.at(end))) {
            ++end;
        }
        if (end - begin > 1 && isIdentifierStart(line.at(begin))) {
            words.insert(line.mid(begin, end - begin).toString());
        }
        begin = end;
    }
    return words;
}

class IdentifierIndex final : public QObject {
    Q_OBJECT

public:
    explicit IdentifierIndex(Document *document) : QObject(document), document_(document)
    {
        timer_.setSingleShot(true);
        connect(&timer_, &QTimer::timeout, this, &IdentifierIndex::indexSlice);
        connect(document, &Document::lineWrapped, this, [this] { structureChanged_ = true; });
        connect(document, &Document::lineUnwrapped, this, [this] { structureChanged_ = true; });
        connect(document, &Document::textInserted, this, [this](Document *, Cursor at, const QString &text) {
            changedLines_.insert(at.line());
            structureChanged_ |= text.contains(u'\n');
        });
        connect(document, &Document::textRemoved, this, [this](Document *, Range range, const QString &) {
            changedLines_.insert(range.start().line());
            structureChanged_ |= !range.onSingleLine();
        });
        connect(document, &Document::textChanged, this, &IdentifierIndex::applyChanges);
        connect(document, &Document::documentUrlChanged, this, &IdentifierIndex::clear);
    }

    void setActive(View *view, bool active)
    {
        if (active) {
            activeViews_.insert(view);
            schedule();
        } else {
            activeViews_.remove(view);
            if (activeViews_.isEmpty()) {
                timer_.stop();
            }
        }
    }

    bool containsDistant(const QString &word, int line) const
    {
        const auto found = occurrences_.find(word);
        return found != occurrences_.end() && distantOnly(found->second, line);
    }

    QStringList matches(const QString &prefix, int line) const
    {
        QStringList results;
        for (auto entry = occurrences_.lower_bound(prefix);
             entry != occurrences_.end() && entry->first.startsWith(prefix) && results.size() < kMaxItems;
             ++entry) {
            if (entry->first != prefix && distantOnly(entry->second, line)) {
                results.append(entry->first);
            }
        }
        return results;
    }

Q_SIGNALS:
    void changed();

private:
    static bool distantOnly(const std::set<int> &positions, int cursor)
    {
        const auto nearby = positions.lower_bound(std::max(0, cursor - kKateWordRadius));
        return nearby == positions.end() || *nearby - cursor >= kKateWordRadius;
    }

    void schedule()
    {
        if (!activeViews_.isEmpty() && document_->lines() > kKateWordRadius
            && std::ssize(lines_) < document_->lines() && !timer_.isActive()) {
            timer_.start(0);
        }
    }

    void clear()
    {
        timer_.stop();
        lines_.clear();
        occurrences_.clear();
        schedule();
        emit changed();
    }

    void registerLine(int line, const QSet<QString> &words)
    {
        for (const auto &word : words) {
            occurrences_[word].insert(line);
        }
    }

    void applyChanges()
    {
        const auto changedLines = std::exchange(changedLines_, {});
        if (std::exchange(structureChanged_, false) || changedLines.isEmpty()
            || document_->lines() < std::ssize(lines_)) {
            clear();
            return;
        }
        for (const int line : changedLines) {
            if (line < 0 || line >= std::ssize(lines_)) {
                continue;
            }
            auto &old = lines_[line];
            auto words = identifiers(document_->line(line));
            if (old == words) {
                continue;
            }
            for (const auto &word : old) {
                auto entry = occurrences_.find(word);
                entry->second.erase(line);
                if (entry->second.empty()) {
                    occurrences_.erase(entry);
                }
            }
            registerLine(line, words);
            old = std::move(words);
        }
        schedule();
        emit changed();
    }

    void indexSlice()
    {
        QElapsedTimer elapsed;
        elapsed.start();
        for (int count = 0; count < kLinesPerSlice && std::ssize(lines_) < document_->lines(); ++count) {
            const int line = static_cast<int>(lines_.size());
            lines_.push_back(identifiers(document_->line(line)));
            registerLine(line, lines_.back());
            if (elapsed.elapsed() >= 2) {
                break;
            }
        }
        schedule();
        // Only publish a complete index so a later slice cannot reveal a nearby
        // duplicate and so partially scanned buffers never get stale suggestions.
        if (!timer_.isActive()) {
            emit changed();
        }
    }

public:
    bool ready() const { return std::ssize(lines_) == document_->lines(); }

private:
    Document *document_;
    QTimer timer_;
    QSet<View *> activeViews_;
    QSet<int> changedLines_;
    std::vector<QSet<QString>> lines_;
    std::map<QString, std::set<int>> occurrences_;
    bool structureChanged_ = false;
};

class DistantIdentifierCompletion final : public KTextEditor::CodeCompletionModel,
                                          public KTextEditor::CodeCompletionModelControllerInterface {
    Q_OBJECT
    Q_INTERFACES(KTextEditor::CodeCompletionModelControllerInterface)

public:
    explicit DistantIdentifierCompletion(View *view) : CodeCompletionModel(view), view_(view)
    {
        setObjectName(u"distant-identifier-completion"_s);
        auto *document = view->document();
        index_ = document->findChild<IdentifierIndex *>(Qt::FindDirectChildrenOnly);
        if (index_ == nullptr) {
            index_ = new IdentifierIndex(document);
        }
        view->registerCompletionModel(this);
        connect(view, &View::configChanged, this, &DistantIdentifierCompletion::updateIndexActivity);
        connect(view, &View::focusIn, this, &DistantIdentifierCompletion::updateIndexActivity);
        connect(view, &View::focusOut, this, [this] {
            aborted(view_);
            index_->setActive(view_, false);
        });
        connect(view, &View::cursorPositionChanged, this, &DistantIdentifierCompletion::queueUpdate);
        connect(document, &Document::highlightingModeChanged, this, &DistantIdentifierCompletion::updateIndexActivity);
        connect(index_, &IdentifierIndex::changed, this, &DistantIdentifierCompletion::queueUpdate);
        updateIndexActivity();
    }

    ~DistantIdentifierCompletion() override
    {
        if (index_) {
            index_->setActive(view_, false);
        }
    }

    bool shouldStartCompletion(View *view, const QString &text, bool userInsertion, const Cursor &at) override
    {
        auto *native = wordController();
        return eligible() && native && !view->selection()
            && native->shouldStartCompletion(view, text, userInsertion, at);
    }

    Range completionRange(View *view, const Cursor &at) override
    {
        auto *native = wordController();
        return eligible() && native && !view->selection() ? native->completionRange(view, at) : Range::invalid();
    }

    bool shouldAbortCompletion(View *view, const Range &range, const QString &prefix) override
    {
        if (!eligible() || view->selection() || !anchor_.isValid() || range.start() != anchor_) {
            return true;
        }
        return CodeCompletionModelControllerInterface::shouldAbortCompletion(view, range, prefix);
    }

    void completionInvoked(View *, const Range &range, InvocationType type) override
    {
        anchor_ = range.start();
        automatic_ = type == AutomaticInvocation;
        setItems(currentItems());
    }

    void aborted(View *) override { anchor_ = Cursor::invalid(); }
    bool shouldHideItemsWithEqualNames() const override { return true; }

    QVariant data(const QModelIndex &index, int role) const override
    {
        if (!index.isValid() || index.row() >= items_.size()) {
            return {};
        }
        if (index.column() == Name && role == Qt::DisplayRole) {
            return items_.at(index.row());
        }
        if (index.column() == Icon && role == Qt::DecorationRole) {
            return QIcon::fromTheme(u"insert-text"_s);
        }
        if (role == UnimportantItemRole) {
            return true;
        }
        return {};
    }

    void executeCompletionItem(View *view, const Range &range, const QModelIndex &item) const override
    {
        const QString prefix = currentPrefix();
        if (!eligible() || !index_->ready() || prefix.isEmpty() || range.start() != anchor_
            || !item.isValid() || item.row() >= items_.size()) {
            return;
        }
        const QString candidate = items_.at(item.row());
        if (candidate != prefix && candidate.startsWith(prefix) && index_->containsDistant(candidate, anchor_.line())) {
            view->document()->replaceText(range, candidate);
        }
    }

private:
    CodeCompletionModelControllerInterface *wordController() const
    {
        for (auto *model : view_->codeCompletionModels()) {
            // There is no public Word Completion config key. Observe the actual
            // model Kate registers only when that per-view setting is enabled.
            if (model->inherits("KateWordCompletionModel")) {
                return qobject_cast<CodeCompletionModelControllerInterface *>(model);
            }
        }
        return nullptr;
    }

    bool eligible() const
    {
        const auto *document = view_->document();
        const auto mode = document->highlightingMode();
        return document->isReadWrite() && (mode == u"Verilog" || mode == u"SystemVerilog")
            && wordController();
    }

    QString currentPrefix() const
    {
        const Cursor caret = view_->cursorPosition();
        if (!anchor_.isValid() || caret.line() != anchor_.line() || caret.column() <= anchor_.column()) {
            return {};
        }
        const QString prefix = view_->document()->text(Range(anchor_, caret));
        if (prefix.isEmpty() || !isIdentifierStart(prefix.front())
            || !std::all_of(prefix.cbegin(), prefix.cend(), isIdentifierPart)) {
            return {};
        }
        return prefix;
    }

    QStringList currentItems() const
    {
        if (!eligible() || !index_->ready() || view_->selection()) {
            return {};
        }
        const QString prefix = currentPrefix();
        const auto minimum = view_->configValue(u"word-completion-minimal-word-length"_s).toInt();
        if (prefix.isEmpty() || (automatic_ && prefix.size() < minimum)) {
            return {};
        }
        return index_->matches(prefix, anchor_.line());
    }

    void updateIndexActivity()
    {
        if (!eligible()) {
            aborted(view_);
            setItems({});
        }
        index_->setActive(view_, view_->hasFocus() && eligible());
    }

    void queueUpdate()
    {
        if (!anchor_.isValid() || updateQueued_) {
            return;
        }
        updateQueued_ = true;
        QTimer::singleShot(0, this, [this] {
            updateQueued_ = false;
            setItems(view_->hasFocus() && !view_->isHidden() ? currentItems() : QStringList{});
        });
    }

    void setItems(QStringList items)
    {
        if (items == items_) {
            return;
        }
        beginResetModel();
        items_ = std::move(items);
        setRowCount(items_.size());
        endResetModel();
    }

    View *view_;
    QPointer<IdentifierIndex> index_;
    Cursor anchor_ = Cursor::invalid();
    QStringList items_;
    bool automatic_ = false;
    bool updateQueued_ = false;
};

} // namespace

void installDistantIdentifierCompletion(View *view)
{
    new DistantIdentifierCompletion(view);
}

} // namespace vedit::editor

#include "distant_identifier_completion.moc"
