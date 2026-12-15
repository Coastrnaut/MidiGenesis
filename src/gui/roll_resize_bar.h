#pragma once
// MG-2495: four buttons that change the start or the end of the selected notes of the layered piano roll by one grid step
// (one beat without snapping), for people who cannot hold and drag a pointer. Each click runs the roll's own keyboard
// resize, so snapping, lock checks, limits and the single undo step are the same.
// MG-1562: beside them the Isolate menu, the pointer way to the keys I, Shift+I and Escape of the roll.
// MG-1566: the snap switch. MG-1574: "All tracks", held or clicked, edits all visible tracks for a moment. The More menu
// holds what has no button of its own (MG-1503, MG-1560, MG-1566, MG-1575).
#include <QPointer>
#include <QWidget>
#include <array>

class QAction;
class QLayout;
class QMenu;
class QToolButton;

namespace mg::gui {

class LayeredRollWidget;

class RollResizeBar : public QWidget {
    Q_OBJECT
public:
    explicit RollResizeBar(LayeredRollWidget* roll, QWidget* parent = nullptr);
    // The tab widget sizes its corner from the hint, kept within any maximum; the shell grows the tab row to it (MG-2495 FR-004).
    QSize sizeHint() const override { return QWidget::sizeHint().boundedTo(maximumSize()); }

private:
    void refresh();  // usable only while the roll has a selection

    QPointer<LayeredRollWidget> roll_;
    std::array<QToolButton*, 4> buttons_{};
    QToolButton* isolate_ = nullptr;
    QAction* showAll_ = nullptr;
    void refreshIsolation();
    QToolButton* snap_ = nullptr;
    QToolButton* widen_ = nullptr;
    QAction* fold_ = nullptr;
    QAction* setVelocity_ = nullptr;
    QMenu* quantize_ = nullptr;
    void addTools(QLayout* row);
    void refreshTools();
    void askDrumRow();
    void askVelocity();
};

}  // namespace mg::gui
