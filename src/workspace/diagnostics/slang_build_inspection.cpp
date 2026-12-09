#include "slang_build_inspection.h"

#include <QClipboard>
#include <QComboBox>
#include <QCoreApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QShortcut>
#include <QSignalBlocker>
#include <QTextCursor>
#include <QVBoxLayout>

namespace vedit::workspace::diagnostics {
namespace {

enum class EntryKind { Build, Unit, Aliases };

QString text(const char *source)
{
    return QCoreApplication::translate("SlangBuildInspection", source);
}

QString statusMessage(const QString &state, bool project)
{
    if (state == QLatin1String("noDocument")) {
        return text("Open a source file to inspect its realtime inputs.");
    }
    if (state == QLatin1String("noAnalysis")) {
        return text("Realtime analysis is unavailable for the active document.");
    }
    if (state == QLatin1String("notSlang")) {
        return text("The active realtime backend is not Slang.");
    }
    if (state == QLatin1String("pending")) {
        return text("Waiting for Slang to acknowledge the active document's build file.");
    }
    if (state == QLatin1String("failed")) {
        return text("The current Slang session failed. No build file can be confirmed.");
    }
    if (state == QLatin1String("acknowledged")) {
        return text("Snapshot of the build file acknowledged by Slang. Refresh to inspect the current session.");
    }
    return project ? text("No acknowledged project build file is available.")
                   : text("No generated build file is available for these standalone inputs.");
}

QString unitText(const QString &path)
{
    constexpr qint64 maxBytes = 4 * 1024 * 1024;
    const QFileInfo info(path);
    QFile file(path);
    if (!info.isFile() || info.isSymLink() || !file.open(QIODevice::ReadOnly)) {
        return {};
    }
    const QByteArray bytes = file.read(maxBytes + 1);
    if (bytes.size() > maxBytes || file.error() != QFileDevice::NoError || !file.atEnd()) {
        return {};
    }
    return QString::fromUtf8(bytes);
}

QString aliasText(const QString &path)
{
    const QDir directory(path);
    const QFileInfoList entries = directory.entryInfoList(QDir::Files | QDir::System, QDir::Name);
    QStringList aliases;
    for (const QFileInfo &entry : entries) {
        if (entry.isSymLink()) {
            aliases.append(QStringLiteral("%1 → %2").arg(entry.fileName(), entry.symLinkTarget()));
        }
    }
    return aliases.join(QLatin1Char('\n'));
}

} // namespace

void showSlangBuildInspection(QWidget *parent, const std::function<QJsonObject()> &inspect)
{
    QDialog dialog(parent);
    dialog.setObjectName(QStringLiteral("slang-build-inspection"));
    dialog.setWindowTitle(text("Realtime Slang Filelist"));
    dialog.resize(820, 570);
    auto *layout = new QVBoxLayout(&dialog);
    auto *document = new QLabel(&dialog);
    auto *status = new QLabel(&dialog);
    for (QLabel *label : {document, status}) {
        label->setTextFormat(Qt::PlainText);
        label->setWordWrap(true);
        label->setTextInteractionFlags(Qt::TextSelectableByMouse);
        layout->addWidget(label);
    }
    auto *entries = new QComboBox(&dialog);
    entries->setObjectName(QStringLiteral("slang-inspection-artifact"));
    entries->setAccessibleName(text("Generated input"));
    entries->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    entries->setMinimumContentsLength(24);
    layout->addWidget(entries);
    auto *path = new QLineEdit(&dialog);
    path->setObjectName(QStringLiteral("slang-inspection-path"));
    path->setAccessibleName(text("Absolute path"));
    path->setReadOnly(true);
    layout->addWidget(path);
    auto *contents = new QPlainTextEdit(&dialog);
    contents->setObjectName(QStringLiteral("slang-inspection-text"));
    contents->setAccessibleName(text("Input contents"));
    contents->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    contents->setLineWrapMode(QPlainTextEdit::NoWrap);
    contents->setReadOnly(true);
    layout->addWidget(contents, 1);

    auto *findRow = new QHBoxLayout;
    auto *search = new QLineEdit(&dialog);
    search->setObjectName(QStringLiteral("slang-inspection-search"));
    search->setAccessibleName(text("Find in input"));
    search->setPlaceholderText(text("Find in input"));
    auto *find = new QPushButton(text("Find Next"), &dialog);
    find->setAutoDefault(false);
    findRow->addWidget(search, 1);
    findRow->addWidget(find);
    layout->addLayout(findRow);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
    auto *copy = buttons->addButton(text("Copy Contents"), QDialogButtonBox::ActionRole);
    copy->setObjectName(QStringLiteral("slang-inspection-copy"));
    auto *refresh = buttons->addButton(text("Refresh"), QDialogButtonBox::ActionRole);
    refresh->setObjectName(QStringLiteral("slang-inspection-refresh"));
    layout->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    QJsonObject snapshot;
    QString displayedText;
    const auto showEntry = [&]() {
        const int current = entries->currentIndex();
        displayedText.clear();
        QString unavailable;
        if (current >= 0) {
            const QString selected = entries->itemData(current, Qt::UserRole + 1).toString();
            path->setText(selected);
            path->setCursorPosition(0);
            switch (static_cast<EntryKind>(entries->itemData(current).toInt())) {
            case EntryKind::Build:
                displayedText = snapshot.value(QStringLiteral("text")).toString();
                break;
            case EntryKind::Unit:
                displayedText = unitText(selected);
                unavailable = text("This generated unit is unavailable or exceeds 4 MiB.");
                break;
            case EntryKind::Aliases:
                displayedText = aliasText(selected);
                unavailable = text("No private symlink aliases are available.");
                break;
            }
        } else {
            path->clear();
        }
        contents->setPlaceholderText(unavailable);
        contents->setPlainText(displayedText);
        copy->setEnabled(!displayedText.isEmpty());
        search->setEnabled(!displayedText.isEmpty());
        find->setEnabled(!displayedText.isEmpty());
    };
    const auto reload = [&]() {
        snapshot = inspect();
        const QString state = snapshot.value(QStringLiteral("state")).toString();
        const bool project = snapshot.value(QStringLiteral("projectScope")).toBool();
        const QString active = snapshot.value(QStringLiteral("document")).toString();
        const QString workspace = snapshot.value(QStringLiteral("workspace")).toString();
        document->setText(active.isEmpty() ? QString() : text("Active document: %1").arg(active));
        document->setVisible(!active.isEmpty());
        QString message = statusMessage(state, project);
        if (!workspace.isEmpty()) {
            const QString scope = project ? text("Project scope: %1").arg(workspace)
                                          : text("Standalone file scope");
            message.prepend(scope + QLatin1Char('\n'));
        }
        if (state == QLatin1String("acknowledged")) {
            const QString archive = snapshot.value(QStringLiteral("privateLibrary")).toString();
            if (!archive.isEmpty()) {
                message += QLatin1Char('\n') + text("VEdit added a private -y directory for library aliases.");
            }
            const int userDirs = snapshot.value(QStringLiteral("projectLibraries")).toInt();
            message += QLatin1Char('\n') + (userDirs == 0 ? text("No project -y options were forwarded.")
                                                           : text("Project -y options forwarded: %1").arg(userDirs));
        }
        status->setText(message);
        const QSignalBlocker block(entries);
        entries->clear();
        if (state == QLatin1String("acknowledged")) {
            const auto add = [&](const QString &name, EntryKind kind, const QString &absolutePath) {
                entries->addItem(name, static_cast<int>(kind));
                entries->setItemData(entries->count() - 1, absolutePath, Qt::UserRole + 1);
            };
            add(text("Acknowledged build file"), EntryKind::Build,
                snapshot.value(QStringLiteral("path")).toString());
            for (const QJsonValue &value : snapshot.value(QStringLiteral("units")).toArray()) {
                const QJsonObject unit = value.toObject();
                const QString source = unit.value(QStringLiteral("source")).toString();
                add(text("Compilation unit for %1").arg(QFileInfo(source).fileName()),
                    EntryKind::Unit, unit.value(QStringLiteral("path")).toString());
                entries->setItemData(entries->count() - 1, source, Qt::ToolTipRole);
            }
            const QString library = snapshot.value(QStringLiteral("privateLibrary")).toString();
            if (!library.isEmpty()) {
                add(text("Private library aliases"), EntryKind::Aliases, library);
            }
        }
        entries->setEnabled(entries->count() > 0);
        path->setEnabled(entries->count() > 0);
        showEntry();
    };
    const auto findNext = [&]() {
        if (search->text().isEmpty() || contents->find(search->text())) {
            return;
        }
        const QTextCursor before = contents->textCursor();
        contents->moveCursor(QTextCursor::Start);
        if (!contents->find(search->text())) {
            contents->setTextCursor(before);
        }
    };
    QObject::connect(entries, &QComboBox::currentIndexChanged, &dialog, showEntry);
    QObject::connect(copy, &QPushButton::clicked, &dialog, [&]() {
        QGuiApplication::clipboard()->setText(displayedText);
    });
    QObject::connect(refresh, &QPushButton::clicked, &dialog, reload);
    QObject::connect(find, &QPushButton::clicked, &dialog, findNext);
    QObject::connect(search, &QLineEdit::returnPressed, &dialog, findNext);
    auto *findShortcut = new QShortcut(QKeySequence::Find, &dialog);
    QObject::connect(findShortcut, &QShortcut::activated, search, [search]() { search->setFocus(); });
    reload();
    dialog.exec();
}

} // namespace vedit::workspace::diagnostics
