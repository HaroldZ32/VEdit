#include "trace_dialog.h"

#include "../jump/jump_registry.h"

#include <QCoreApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileInfo>
#include <QHash>
#include <QHeaderView>
#include <QJsonArray>
#include <QLabel>
#include <QMainWindow>
#include <QPushButton>
#include <QRegularExpression>
#include <QStatusBar>
#include <QStringList>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace vedit::workspace::signal_trace {
namespace {
constexpr int kLocationRole = Qt::UserRole;
constexpr int kSignalPathRole = Qt::UserRole + 1;

QString stopNotice(const QJsonObject &answer)
{
    const auto reason = answer.value(QStringLiteral("stopReason")).toString();
    const int depth = answer.value(QStringLiteral("stopDepth")).toInt();
    const int displayed = answer.value(QStringLiteral("layerWidth")).toInt();
    const bool more = answer.value(QStringLiteral("moreEndpoints")).toBool();
    if (reason == QLatin1String("scan")) {
        return QCoreApplication::translate("VEdit", "The trace scan reached its limit. More connections or instances may exist.");
    }
    if (reason == QLatin1String("width")) {
        if (more) {
            return QCoreApplication::translate("VEdit", "Stopped at hop %1. Showing %2 endpoints at this hop. More endpoints exist.")
                .arg(depth).arg(displayed);
        }
        if (answer.value(QStringLiteral("moreMatches")).toBool()) {
            return QCoreApplication::translate("VEdit", "Stopped at hop %1. Showing %2 endpoints from the sampled signal instances.")
                .arg(depth).arg(displayed);
        }
        return QCoreApplication::translate("VEdit", "Stopped at hop %1 because it has more than 10 endpoints. All endpoints at this hop are shown.").arg(depth);
    }
    if (reason == QLatin1String("depth")) {
        return QCoreApplication::translate("VEdit", "Stopped at hop %1. Jump to an endpoint and run the chain again to continue.").arg(depth);
    }
    if (more) {
        return QCoreApplication::translate("VEdit", "Showing %1 endpoints. More endpoints exist.").arg(displayed);
    }
    if (answer.value(QStringLiteral("truncated")).toBool()) {
        return QCoreApplication::translate("VEdit", "The trace result is incomplete.");
    }
    return {};
}

QString connectionText(const QString &detail)
{
    static const QRegularExpression port(QStringLiteral(R"(^Port (.+) \((In|Out|InOut)\)$)"));
    const auto match = port.match(detail);
    if (match.hasMatch()) {
        const QString direction = match.captured(2);
        const QString label = direction == QLatin1String("In") ? QCoreApplication::translate("SignalTrace", "In")
            : direction == QLatin1String("Out") ? QCoreApplication::translate("SignalTrace", "Out")
            : QCoreApplication::translate("SignalTrace", "InOut");
        return QCoreApplication::translate("SignalTrace", "Port %1 (%2)").arg(match.captured(1), label);
    }
    static const QHash<QString, const char *> labels{
        {QStringLiteral("assign"), QT_TRANSLATE_NOOP("SignalTrace", "assign")},
        {QStringLiteral("procedural"), QT_TRANSLATE_NOOP("SignalTrace", "procedural")},
        {QStringLiteral("Always"), QT_TRANSLATE_NOOP("SignalTrace", "Always")},
        {QStringLiteral("AlwaysComb"), QT_TRANSLATE_NOOP("SignalTrace", "AlwaysComb")},
        {QStringLiteral("AlwaysFF"), QT_TRANSLATE_NOOP("SignalTrace", "AlwaysFF")},
        {QStringLiteral("AlwaysLatch"), QT_TRANSLATE_NOOP("SignalTrace", "AlwaysLatch")},
        {QStringLiteral("Initial"), QT_TRANSLATE_NOOP("SignalTrace", "Initial")},
        {QStringLiteral("Final"), QT_TRANSLATE_NOOP("SignalTrace", "Final")},
    };
    const char *source = labels.value(detail);
    return source != nullptr ? QCoreApplication::translate("SignalTrace", source) : detail;
}

QTreeWidgetItem *addRow(QTreeWidgetItem *parent, const QJsonObject &node, bool full, bool root)
{
    auto *row = new QTreeWidgetItem(parent);
    const auto peer = node.value(QStringLiteral("peerLocation")).toObject();
    const bool jumpToPeer = full && !locationOf(peer).file.isEmpty();
    const auto source = jumpToPeer ? peer : node.value(QStringLiteral("location")).toObject();
    const Location location = locationOf(source);
    if (full && !location.file.isEmpty()) {
        row->setData(0, kSignalPathRole, node.value(QStringLiteral("signalPath")).toString());
    }
    QString detail = connectionText(node.value(QStringLiteral("detail")).toString());
    if (node.value(QStringLiteral("cycle")).toBool()) {
        detail += QCoreApplication::translate("VEdit", " · Cycle");
    }
    if (full && !root) {
        const auto from = node.value(QStringLiteral("from"));
        const auto to = node.value(QStringLiteral("to"));
        row->setText(0, from.toString(QCoreApplication::translate("SignalTrace", "No upstream signal identified")));
        row->setText(1, to.toString(QCoreApplication::translate("SignalTrace", "No downstream signal identified")));
        row->setToolTip(1, row->text(1));
    } else {
        row->setText(0, node.value(QStringLiteral("path")).toString());
        if (full) {
            detail = QCoreApplication::translate("VEdit", "Signal instance");
        }
    }
    row->setToolTip(0, row->text(0));
    const int detailColumn = full ? 2 : 1;
    row->setText(detailColumn, detail);
    row->setToolTip(detailColumn, detail);
    if (!location.file.isEmpty()) {
        const int locationColumn = detailColumn + 1;
        row->setText(locationColumn, QStringLiteral("%1:%2:%3").arg(QFileInfo(location.file).fileName())
                                     .arg(location.line + 1).arg(location.column + 1));
        row->setToolTip(locationColumn, location.file);
        row->setData(0, kLocationRole, source.toVariantMap());
    }
    for (const auto &child : node.value(QStringLiteral("children")).toArray()) {
        addRow(row, child.toObject(), full, false);
    }
    return row;
}
}

Location locationOf(const QJsonObject &object)
{
    return {object.value(QStringLiteral("file")).toString(),
            object.value(QStringLiteral("line")).toInt(), object.value(QStringLiteral("column")).toInt()};
}

bool jumpTo(QWidget *host, const Location &location)
{
    if (location.file.isEmpty()) {
        return false;
    }
    const auto result = jump::jumpTo(location.file, location.line + 1, location.column + 1);
    if (result.status == jump::JumpStatus::Delivered) {
        return true;
    }
    if (auto *window = qobject_cast<QMainWindow *>(host)) {
        window->statusBar()->showMessage(result.reason, 6000);
    }
    return false;
}

QDialog *showResults(QWidget *host, const QString &title, const QJsonObject &answer, bool full,
                     const QByteArray &headerState, const ActivateEndpoint &activateEndpoint)
{
    auto *dialog = new QDialog(host, Qt::Tool);
    dialog->setObjectName(QStringLiteral("signal-trace-results"));
    dialog->setWindowTitle(title);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->resize(full ? 880 : 760, 440);
    auto *layout = new QVBoxLayout(dialog);
    QStringList notices{stopNotice(answer), answer.value(QStringLiteral("warning")).toString(),
                        answer.value(QStringLiteral("partial")).toString()};
    if (answer.value(QStringLiteral("stale")).toBool()) {
        notices.append(QCoreApplication::translate("VEdit", "Showing the previous signal snapshot. Refresh the project to update it."));
    }
    if (answer.value(QStringLiteral("moreMatches")).toBool()) {
        notices.append(QCoreApplication::translate("VEdit", "More signal instances match this source position."));
    }
    notices.removeAll(QString());
    if (!notices.isEmpty()) {
        auto *notice = new QLabel(dialog);
        notice->setObjectName(QStringLiteral("signal-trace-notice"));
        notice->setTextFormat(Qt::PlainText);
        notice->setText(notices.join(QLatin1Char('\n')));
        notice->setWordWrap(true);
        layout->addWidget(notice);
    }
    auto *tree = new QTreeWidget(dialog);
    const QString connection = QCoreApplication::translate("VEdit", "Connection");
    if (full) {
        tree->setHeaderLabels({QCoreApplication::translate("SignalTrace", "From signal"),
                               QCoreApplication::translate("SignalTrace", "To signal"), connection,
                               QCoreApplication::translate("SignalTrace", "Source location")});
        tree->setTreePosition(2);
        tree->setIndentation(12);
    } else {
        tree->setHeaderLabels({QCoreApplication::translate("VEdit", "Signal instance"), connection,
                               QCoreApplication::translate("VEdit", "Source")});
    }
    auto *header = tree->header();
    header->setStyleSheet(QStringLiteral("QHeaderView::section { color: palette(text); }"));
    header->setStretchLastSection(false);
    header->setSectionResizeMode(QHeaderView::Interactive);
    tree->setColumnWidth(0, full ? 270 : 330);
    tree->setColumnWidth(1, full ? 235 : 200);
    tree->setColumnWidth(2, 170);
    if (full) {
        tree->setColumnWidth(3, 160);
    }
    if (!headerState.isEmpty()) {
        header->restoreState(headerState);
    }
    tree->setUniformRowHeights(true);
    tree->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    layout->addWidget(tree);
    QTreeWidgetItem *first = nullptr;
    for (const auto &match : answer.value(QStringLiteral("roots")).toArray()) {
        auto *group = addRow(tree->invisibleRootItem(), match.toObject(), full, true);
        if (first == nullptr && group->childCount() > 0) {
            first = group->child(0);
        }
        group->setExpanded(true);
    }
    if (full) {
        tree->expandAll();
    }
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, dialog);
    layout->addWidget(buttons);
    auto *open = buttons->addButton(QCoreApplication::translate("VEdit", "Jump to Source"), QDialogButtonBox::ActionRole);
    open->setAutoDefault(false);
    buttons->button(QDialogButtonBox::Close)->setAutoDefault(false);
    const auto location = [](QTreeWidgetItem *item) {
        return item != nullptr
            ? locationOf(QJsonObject::fromVariantMap(item->data(0, kLocationRole).toMap()))
            : Location{};
    };
    const auto activate = [activateEndpoint, location](QTreeWidgetItem *item) {
        if (item != nullptr) {
            activateEndpoint(location(item), item->data(0, kSignalPathRole).toString());
        }
    };
    QObject::connect(tree, &QTreeWidget::itemActivated, dialog, activate);
    QObject::connect(tree, &QTreeWidget::currentItemChanged, dialog,
                     [=](QTreeWidgetItem *item) { open->setEnabled(!location(item).file.isEmpty()); });
    QObject::connect(open, &QPushButton::clicked, dialog, [=]() { activate(tree->currentItem()); });
    QObject::connect(buttons, &QDialogButtonBox::rejected, dialog, &QDialog::close);
    open->setEnabled(false);
    tree->setCurrentItem(first);
    tree->setFocus();
    dialog->show();
    return dialog;
}
}
