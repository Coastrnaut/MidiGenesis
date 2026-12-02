#pragma once
// MG-602 Simple and Professional levels in the Studio 2.0 window. Follows the presentation model's level (the MG-395
// header switch, Ctrl+Shift+L and the MG-394 Simple mode) and applies the Qt-free catalogue rule
// (mg::shell::levels) to the view only:
// - AI composer and Compare tabs that the catalogue puts at Professional are hidden at Simple (the widgets stay, with
//   their state; nothing is closed or deleted);
// - docks that the catalogue puts at Professional and that were open at Professional are closed at Simple (by the
//   MG-395 layout step or here) and remembered; choosing Professional opens exactly those again (the MG-395 layouts
//   still decide the defaults);
// - the Review hub (MG-600) and the Settings window (never filtered) follow.
// An explicit request (a menu, the palette, the Panels tab) still opens a Professional panel at Simple. Switching never
// changes the song, its revision, selection, locks, transport or any setting except the level, and contacts nothing.
#include <QList>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QString>

#include "midigenesis/shell/presentation.h"

class QDockWidget;
class QTabWidget;

namespace mg::gui {

class MainWindow;
class ReviewHub;

class LevelPresenter : public QObject {
    Q_OBJECT
public:
    explicit LevelPresenter(MainWindow* window);
    void apply(mg::shell::Level l);
    mg::shell::Level applied() const { return applied_; }
    // Docks this presenter closed at Simple (reopened at Professional).
    QStringList closedDocks() const { return QStringList(closed_.begin(), closed_.end()); }
    // MG-600 join: the Review hub follows the level and the catalogue rule (explicit section requests still reveal).
    void addReviewHub(ReviewHub* hub);

private:
    void applyTabs(QTabWidget* tabs, const QString& dock, mg::shell::Level l);
    void track(QDockWidget* d);
    QPointer<MainWindow> w_;
    QSet<QString> closed_;
    QSet<QString> proOpen_;  // Professional docks open at the Professional level
    QList<QPointer<ReviewHub>> hubs_;
    mg::shell::Level applied_ = mg::shell::Level::Professional;
};

// Installs the presenter on a Studio 2.0 window (idempotent; null for the classic shell).
LevelPresenter* installLevelPresenter(MainWindow* window);

}  // namespace mg::gui
