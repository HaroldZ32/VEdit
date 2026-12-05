#pragma once

// Panel seam of the application shell.
//
// The shell owns the QMainWindow and the docks; the panels the product needs
// (file tree, search, terminal, VCS, outline) are registered here as *specs* and
// inserted as docks only when asked for. Panel *content* belongs to the owning
// lane: each spec carries a factory. Batch 20261110 (AC-1.6): a spec WITHOUT a
// factory does not render at all — there is no shell placeholder any more, so an
// unowned dock simply does not appear (it used to show developer text). Lanes
// register their factories through ApplicationShell/PanelRegistry::setFactory().
#include <QHash>
#include <QMetaObject>
#include <QList>
#include <QString>
#include <QStringList>
#include <Qt>

#include <functional>

class QDockWidget;
class QMainWindow;
class QWidget;

namespace vedit::app {

struct PanelSpec {
    QString id;                       // stable id, e.g. "file-tree"
    QString title;                    // dock title
    QString owner;                    // lane that owns the content
    Qt::DockWidgetArea area = Qt::LeftDockWidgetArea;
    std::function<QWidget *()> factory; // empty => the dock does not render (AC-1.6)
};

class PanelRegistry {
public:
    PanelRegistry();
    ~PanelRegistry();

    // 给 dock 装上卡片外观（veditDockCard 属性 + 浅色投影 + 调色板监听）。注册表
    // 插入的 dock 自动调用；lane 自建、绕过注册表的 dock（Project）也要调它，
    // 两边才会长得一样。
    static void applyCardChrome(QDockWidget *dock);

    void addPanel(PanelSpec spec);
    void removePanel(const QString &id);
    bool contains(const QString &id) const;
    // AC-1.3 (batch 1b): the registered title, so the shell can build a View-menu
    // toggle for a panel a lane registered AFTER the shell constructor (module
    // tree). Empty for an unknown id.
    QString title(const QString &id) const;
    QStringList ids() const;                 // registration order
    QStringList insertedIds() const;         // docks that currently exist
    void setFactory(const QString &id, std::function<QWidget *()> factory);
    // Batch 20261110 (AC-1.6): INERT. It is kept only because the module-tree lane
    // (outside this task's write scope) still calls it; the placeholder it used to
    // configure no longer exists. Delete the calls, then this declaration.
    void setPlaceholderHint(const QString &id, const QString &hint);
    // T129: the shell installs this once; every dock reports visibility changes
    // (X button / menu / programmatic hide/show) so the View-menu check state
    // can follow the dock in both directions.
    void setVisibilityListener(std::function<void(const QString &id, bool visible)> listener);

    // Creates and inserts the dock on first request; later calls return the
    // existing dock. Returns nullptr for an unknown id, before a window is known,
    // or when the spec has no factory (AC-1.6: an unowned panel does not render).
    QDockWidget *insert(const QString &id, QMainWindow *window, bool restoreSavedState = false);
    QDockWidget *dock(const QString &id) const;
    bool isInserted(const QString &id) const;
    bool isVisible(const QString &id) const;
    void showPanel(const QString &id, QMainWindow *window);
    void hidePanel(const QString &id);
    // Inserts if needed, otherwise flips visibility. Returns the new visibility.
    bool toggle(const QString &id, QMainWindow *window);
    QList<QDockWidget *> docks() const;
    Qt::DockWidgetArea area(const QString &id) const;

private:
    QHash<QString, PanelSpec> specs_;
    QHash<QString, QDockWidget *> docks_;
    std::function<void(const QString &id, bool visible)> visibilityListener_;
    QList<QMetaObject::Connection> visibilityConnections_;
    QStringList order_;
    QMainWindow *window_ = nullptr;
};

} // namespace vedit::app
