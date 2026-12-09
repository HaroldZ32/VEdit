#include "distant_identifier_completion.h"

#include <KTextEditor/CodeCompletionModel>
#include <KTextEditor/CodeCompletionModelControllerInterface>
#include <KTextEditor/Document>
#include <KTextEditor/View>

#include <QElapsedTimer>
#include <QIcon>
#include <QPointer>
#include <QSet>
#include <QThreadPool>
#include <QTimer>

#include <algorithm>
#include <limits>
#include <map>
#include <memory>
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
constexpr int kImmediateRows = 16;
constexpr int kMaxSpliceRows = 4096;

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

    struct IndexedLine {
        int number;
        QSet<QString> words;
    };

    struct ByLineNumber {
        using is_transparent = void;
        bool operator()(const IndexedLine *a, const IndexedLine *b) const { return a->number < b->number; }
        bool operator()(const IndexedLine *a, int b) const { return a->number < b; }
        bool operator()(int a, const IndexedLine *b) const { return a < b->number; }
    };
    using LineSet = std::set<IndexedLine *, ByLineNumber>;

public:
    explicit IdentifierIndex(Document *document) : QObject(document), document_(document), observedLines_(document->lines())
    {
        timer_.setSingleShot(true);
        connect(&timer_, &QTimer::timeout, this, &IdentifierIndex::indexSlice);
        connect(document, &Document::lineWrapped, this, [this](Document *, Cursor at) {
            if (dirtyLast_ >= at.line()) {
                ++dirtyLast_;
            }
            ++lineDelta_;
            structural_ = true;
            noteRange(at.line(), at.line() + 1);
        });
        connect(document, &Document::lineUnwrapped, this, [this](Document *, int removedLine) {
            if (dirtyLast_ >= removedLine) {
                --dirtyLast_;
            }
            --lineDelta_;
            structural_ = true;
            noteRange(removedLine - 1, removedLine - 1);
        });
        connect(document, &Document::textInserted, this, [this](Document *, Cursor at, const QString &) {
            noteTextChange(at.line());
        });
        connect(document, &Document::textRemoved, this, [this](Document *, Range range, const QString &) {
            noteTextChange(std::min(range.start().line(), document_->lines() - 1));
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

    bool ready() const
    {
        return dirtyLast_ < 0 && pending_.empty() && std::ssize(lines_) == document_->lines();
    }

Q_SIGNALS:
    void changed();

private:
    static bool distantOnly(const LineSet &positions, int cursor)
    {
        const auto nearby = positions.lower_bound(std::max(0, cursor - kKateWordRadius));
        return nearby == positions.end() || (*nearby)->number - cursor >= kKateWordRadius;
    }

    void noteRange(int first, int last)
    {
        dirtyFirst_ = std::min(dirtyFirst_, first);
        dirtyLast_ = std::max(dirtyLast_, last);
    }

    void noteTextChange(int line)
    {
        noteRange(line, line);
        if (!structural_) {
            changedLines_.insert(line);
        }
    }

    void schedule()
    {
        if (!activeViews_.isEmpty() && document_->lines() > kKateWordRadius && !ready() && !timer_.isActive()) {
            timer_.start(0);
        }
    }

    void resetTransaction()
    {
        dirtyFirst_ = std::numeric_limits<int>::max();
        dirtyLast_ = -1;
        lineDelta_ = 0;
        structural_ = false;
        changedLines_.clear();
    }

    void clear()
    {
        timer_.stop();
        pending_.clear();
        if (!lines_.empty()) {
            // A full replacement/reload has no reusable line identities. Destroy
            // the detached value-only index away from the editor event loop.
            QThreadPool::globalInstance()->start(
                [oldLines = std::exchange(lines_, {}), oldWords = std::exchange(occurrences_, {})] {
                    Q_UNUSED(oldLines);
                    Q_UNUSED(oldWords);
                });
        }
        observedLines_ = document_->lines();
        resetTransaction();
        schedule();
        emit changed();
    }

    void forget(IndexedLine &line)
    {
        pending_.erase(&line);
        for (const auto &word : std::as_const(line.words)) {
            auto entry = occurrences_.find(word);
            entry->second.erase(&line);
            if (entry->second.empty()) {
                occurrences_.erase(entry);
            }
        }
    }

    void indexLine(IndexedLine &line)
    {
        auto words = identifiers(document_->line(line.number));
        if (words == line.words) {
            pending_.erase(&line);
            return;
        }
        forget(line);
        for (const auto &word : std::as_const(words)) {
            occurrences_[word].insert(&line);
        }
        line.words = std::move(words);
    }

    void spliceRows(int first, int oldEnd, int newEnd)
    {
        const int cached = static_cast<int>(lines_.size());
        if (first >= cached && cached != observedLines_) {
            return; // Initial scan has not reached this edit.
        }
        const int keepFrom = std::min(oldEnd, cached);
        const int inserted = newEnd - first;
        for (int row = first; row < keepFrom; ++row) {
            forget(*lines_[row]);
        }
        const int shift = newEnd - keepFrom;
        if (shift > 0) {
            lines_.resize(cached + shift);
            std::move_backward(lines_.begin() + keepFrom, lines_.begin() + cached, lines_.end());
        } else if (shift < 0) {
            std::move(lines_.begin() + keepFrom, lines_.end(), lines_.begin() + newEnd);
            lines_.resize(cached + shift);
        }
        // Retained rows shift by the same amount and keep their relative order
        // in every word's ordered occurrence set. Their tokens are not rescanned.
        if (shift != 0) {
            for (int row = newEnd; row < std::ssize(lines_); ++row) {
                lines_[row]->number = row;
            }
        }
        for (int row = first; row < newEnd; ++row) {
            auto line = std::make_unique<IndexedLine>(IndexedLine{row, {}});
            if (inserted <= kImmediateRows) {
                indexLine(*line);
            } else {
                pending_.insert(line.get());
            }
            lines_[row] = std::move(line);
        }
    }

    void applyChanges()
    {
        const int current = document_->lines();
        const int oldEnd = dirtyLast_ + 1 - lineDelta_;
        if (dirtyLast_ < 0 || dirtyFirst_ < 0 || oldEnd < dirtyFirst_ || dirtyLast_ >= current
            || oldEnd > observedLines_ || current - observedLines_ != lineDelta_
            || (structural_ && std::max(dirtyLast_ + 1, oldEnd) - dirtyFirst_ > kMaxSpliceRows)) {
            clear();
            return;
        }
        if (structural_) {
            spliceRows(dirtyFirst_, oldEnd, dirtyLast_ + 1);
        } else {
            for (const int line : std::as_const(changedLines_)) {
                if (line >= 0 && line < std::ssize(lines_)) {
                    indexLine(*lines_[line]);
                }
            }
        }
        observedLines_ = current;
        resetTransaction();
        schedule();
        emit changed();
    }

    void indexSlice()
    {
        QElapsedTimer elapsed;
        elapsed.start();
        for (int count = 0; count < kLinesPerSlice && !ready(); ++count) {
            if (!pending_.empty()) {
                indexLine(**pending_.begin());
            } else if (std::ssize(lines_) < document_->lines()) {
                const int number = static_cast<int>(lines_.size());
                auto line = std::make_unique<IndexedLine>(IndexedLine{number, {}});
                indexLine(*line);
                lines_.push_back(std::move(line));
            }
            if (elapsed.elapsed() >= 2) {
                break;
            }
        }
        schedule();
        // Only publish a complete index so a later slice cannot reveal a nearby
        // duplicate and so partially scanned buffers never get stale suggestions.
        if (ready()) {
            emit changed();
        }
    }

    Document *document_;
    QTimer timer_;
    QSet<View *> activeViews_;
    QSet<int> changedLines_;
    std::vector<std::unique_ptr<IndexedLine>> lines_;
    std::map<QString, LineSet> occurrences_;
    LineSet pending_;
    int observedLines_;
    int dirtyFirst_ = std::numeric_limits<int>::max();
    int dirtyLast_ = -1;
    int lineDelta_ = 0;
    bool structural_ = false;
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
