#pragma once
// MG-2495: four buttons that change the start or the end of the selected notes of the layered piano roll by one grid step
// (one beat without snapping), for people who cannot hold and drag a pointer. Each click runs the roll's own keyboard
// resize, so snapping, lock checks, limits and the single undo step are the same.
#include <QPointer>
#include <QWidget>
#include <array>

class QToolButton;

namespace mg::gui {

class LayeredRollWidget;

class RollResizeBar : public QWidget {
    Q_OBJECT
public:
    explicit RollResizeBar(LayeredRollWidget* roll, QWidget* parent = nullptr);

private:
    void refresh();  // usable only while the roll has a selection

    QPointer<LayeredRollWidget> roll_;
    std::array<QToolButton*, 4> buttons_{};
};

}  // namespace mg::gui
