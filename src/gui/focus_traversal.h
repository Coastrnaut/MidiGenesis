#pragma once
// MG-528 focus traversal: region-ordered Tab/Shift+Tab, F6/Shift+F6 pane jumps and Tab-key normalization (no traps)
// for the studio window and its dialogs. Regions are computed live from the dock layout, so panels that rebuild their
// children keep a logical order. GUI layer only; nothing is persisted.
#include <QList>
#include <QObject>
#include <QString>

class QMainWindow;
class QWidget;

namespace mg::gui {

struct FocusRegion {
    QString id;     // dock objectName, or the central child's objectName ("timeline", "pianoRoll")
    QWidget* root;  // dock or central widget
};

class FocusNavigator : public QObject {
    Q_OBJECT
public:
    explicit FocusNavigator(QMainWindow* window);
    ~FocusNavigator() override;

    // Visible, docked and front-most regions: left docks, central widgets, right docks, bottom docks (creation order).
    QList<FocusRegion> regions() const;
    // Focus targets (visible, enabled, Tab-focusable, no focus proxy) in region order, Qt chain order within a region.
    QList<QWidget*> tabSequence() const;
    // Tab (next) / Shift+Tab; false when focus is not in the sequence (Qt's default then applies).
    bool focusNextPrev(bool next);
    // F6 (+1) / Shift+F6 (-1): first target of the neighbouring region, wrapping; false when there is no region.
    bool focusRegion(int delta);
    QString regionOf(const QWidget* w) const;

    // Text areas move focus on Tab; item views leave on Tab (arrows still move between cells). Idempotent.
    static void normalizeTabKeys(QWidget* root);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;  // normalizes widgets polished later

private:
    QMainWindow* window_;
    bool belongsToWindow(const QWidget* w) const;
};

}  // namespace mg::gui
