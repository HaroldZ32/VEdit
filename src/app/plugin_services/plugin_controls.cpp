#include "plugin_controls.h"

#include "plugin_wire.h"

#include <QHeaderView>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSet>
#include <QTableWidget>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <utility>

namespace vedit::plugins {
namespace {

using ValueChanged = std::function<void(const QJsonValue &)>;

int validateRows(const QJsonArray &rows, qsizetype columns, int depth, QSet<QString> &ids,
                 qsizetype &cellsLeft, QString *message)
{
    if (!rows.isEmpty() && depth > wire::limit(u"treeRowDepth")) {
        *message = QStringLiteral("Dock tree row depth limit reached");
        return -32005;
    }
    for (const auto value : rows) {
        const auto row = value.toObject();
        const QString id = row.value(QStringLiteral("id")).toString();
        if (ids.contains(id)) {
            *message = QStringLiteral("Dock row IDs must be unique within a control");
            return -32602;
        }
        ids.insert(id);
        if (row.value(QStringLiteral("cells")).toArray().size() != columns) {
            *message = QStringLiteral("Each dock row must have exactly one cell per column");
            return -32602;
        }
        cellsLeft -= columns;
        if (cellsLeft < 0) {
            *message = QStringLiteral("Dock cell limit reached");
            return -32005;
        }
        if (const int status = validateRows(row.value(QStringLiteral("children")).toArray(), columns,
                                            depth + 1, ids, cellsLeft, message); status != 0) {
            return status;
        }
    }
    return 0;
}

QStringList strings(const QJsonArray &array)
{
    QStringList result;
    result.reserve(array.size());
    for (const auto value : array) {
        result.append(value.toString());
    }
    return result;
}

void populateTree(QTreeWidgetItem *parent, const QJsonArray &rows)
{
    for (const auto value : rows) {
        const auto row = value.toObject();
        auto *item = new QTreeWidgetItem(parent, strings(row.value(QStringLiteral("cells")).toArray()));
        item->setData(0, Qt::UserRole, row.value(QStringLiteral("id")).toString());
        populateTree(item, row.value(QStringLiteral("children")).toArray());
    }
}

void configureItemView(QAbstractItemView &view, QHeaderView &header)
{
    view.setEditTriggers(QAbstractItemView::NoEditTriggers);
    view.setSelectionBehavior(QAbstractItemView::SelectRows);
    view.setSelectionMode(QAbstractItemView::SingleSelection);
    header.setStretchLastSection(true);
}

QWidget *makeTree(const QJsonObject &spec, const ValueChanged &activated, QWidget *parent)
{
    auto *tree = new QTreeWidget(parent);
    tree->setHeaderLabels(strings(spec.value(QStringLiteral("columns")).toArray()));
    tree->setUniformRowHeights(true);
    configureItemView(*tree, *tree->header());
    populateTree(tree->invisibleRootItem(), spec.value(QStringLiteral("rows")).toArray());
    QObject::connect(tree, &QTreeWidget::itemSelectionChanged, tree, [tree, activated] {
        const auto selection = tree->selectedItems();
        if (!selection.isEmpty()) {
            activated(selection.first()->data(0, Qt::UserRole).toString());
        }
    });
    return tree;
}

QWidget *makeTable(const QJsonObject &spec, const ValueChanged &activated, QWidget *parent)
{
    const QStringList headers = strings(spec.value(QStringLiteral("columns")).toArray());
    const QJsonArray rows = spec.value(QStringLiteral("rows")).toArray();
    auto *table = new QTableWidget(static_cast<int>(rows.size()), static_cast<int>(headers.size()), parent);
    table->setHorizontalHeaderLabels(headers);
    table->verticalHeader()->hide();
    configureItemView(*table, *table->horizontalHeader());
    for (int rowIndex = 0; rowIndex < table->rowCount(); ++rowIndex) {
        const auto row = rows.at(rowIndex).toObject();
        const auto cells = strings(row.value(QStringLiteral("cells")).toArray());
        for (int column = 0; column < table->columnCount(); ++column) {
            table->setItem(rowIndex, column, new QTableWidgetItem(cells.value(column)));
        }
        table->item(rowIndex, 0)->setData(Qt::UserRole, row.value(QStringLiteral("id")).toString());
    }
    QObject::connect(table, &QTableWidget::itemSelectionChanged, table, [table, activated] {
        const auto selection = table->selectedItems();
        if (!selection.isEmpty()) {
            const auto *firstColumn = table->item(selection.first()->row(), 0);
            activated(firstColumn->data(Qt::UserRole).toString());
        }
    });
    return table;
}

QWidget *makeControl(const QJsonObject &spec, const ValueChanged &activated, QWidget *parent)
{
    const QString type = spec.value(QStringLiteral("type")).toString();
    const QString text = spec.value(QStringLiteral("text")).toString();
    if (type == QStringLiteral("tree")) {
        return makeTree(spec, activated, parent);
    }
    if (type == QStringLiteral("table")) {
        return makeTable(spec, activated, parent);
    }
    if (type == QStringLiteral("button")) {
        QString title = text;
        title.replace(QLatin1Char('&'), QStringLiteral("&&"));
        auto *button = new QPushButton(title, parent);
        QObject::connect(button, &QPushButton::clicked, button, [activated] { activated(QJsonValue::Null); });
        return button;
    }
    if (type == QStringLiteral("input")) {
        auto *input = new QLineEdit(parent);
        input->setMaxLength(wire::limit(u"inputCodeUnits"));
        input->setText(text);
        input->setAccessibleName(spec.value(QStringLiteral("id")).toString());
        QObject::connect(input, &QLineEdit::returnPressed, input, [input, activated] {
            activated(input->text());
        });
        return input;
    }
    if (type == QStringLiteral("text")) {
        auto *output = new QPlainTextEdit(parent);
        output->setReadOnly(true);
        output->setPlainText(text);
        return output;
    }
    auto *label = new QLabel(parent);
    label->setTextFormat(Qt::PlainText);
    label->setWordWrap(true);
    label->setText(text);
    return label;
}

} // namespace

int validateControlContents(const QJsonArray &controls, QString *message)
{
    if (controls.size() > wire::limit(u"controlsPerDock")) {
        *message = QStringLiteral("Dock control limit reached");
        return -32005;
    }
    QSet<QString> controlIds;
    qsizetype cellsLeft = wire::limit(u"cellsPerDock");
    for (const auto value : controls) {
        const auto control = value.toObject();
        const QString id = control.value(QStringLiteral("id")).toString();
        if (controlIds.contains(id)) {
            *message = QStringLiteral("Control IDs must be unique within a dock");
            return -32602;
        }
        controlIds.insert(id);
        const QString type = control.value(QStringLiteral("type")).toString();
        if (type == QStringLiteral("input")
            && control.value(QStringLiteral("text")).toString().size() > wire::limit(u"inputCodeUnits")) {
            *message = QStringLiteral("Dock input length limit reached");
            return -32005;
        }
        if (type == QStringLiteral("tree") || type == QStringLiteral("table")) {
            const auto columns = control.value(QStringLiteral("columns")).toArray().size();
            if (columns > wire::limit(u"columnsPerControl")) {
                *message = QStringLiteral("Dock column limit reached");
                return -32005;
            }
            QSet<QString> rowIds;
            if (const int status = validateRows(control.value(QStringLiteral("rows")).toArray(), columns,
                                                1, rowIds, cellsLeft, message); status != 0) {
                return status;
            }
        }
    }
    return 0;
}

PluginControls::PluginControls(Activated activated)
    : activated_(std::move(activated)), layout_(new QVBoxLayout(this))
{
    layout_->setContentsMargins(0, 0, 0, 0);
}

void PluginControls::setControls(const QJsonArray &specs)
{
    auto *page = new QWidget(this);
    auto *contents = new QVBoxLayout(page);
    bool stretches = false;
    for (const auto value : specs) {
        const auto spec = value.toObject();
        const auto id = spec.value(QStringLiteral("id")).toString();
        auto *widget = makeControl(spec, [this, id](const QJsonValue &eventValue) {
            if (activated_) {
                activated_(id, eventValue);
            }
        }, page);
        widget->setObjectName(QStringLiteral("plugin-control-") + id);
        const bool expands = qobject_cast<QAbstractItemView *>(widget) || qobject_cast<QPlainTextEdit *>(widget);
        contents->addWidget(widget, expands ? 1 : 0);
        stretches = stretches || expands;
    }
    if (!stretches) {
        contents->addStretch();
    }
    delete controls_;
    controls_ = page;
    layout_->addWidget(page);
}

} // namespace vedit::plugins
