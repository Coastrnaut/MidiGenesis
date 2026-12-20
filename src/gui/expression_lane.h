#pragma once
// Layered piano roll expression lane (MG-424). A strip under a LayeredRollWidget (same horizontal zoom and scroll)
// showing one lane of the active track: sustain, a non-reserved controller, pitch bend or channel pressure as points
// joined by steps (square markers, not colour alone), or the notes' articulations as text markers.
// Mouse: drag draws a straight line of points on the roll's grid (one beat without snapping) replacing the lane's
// points in that span; a click sets one point; Alt-drag erases the span; Escape cancels. Keys: [ and ] switch lanes;
// in the articulation lane 1-6 set the selected notes' articulation (normal, staccato, legato, accent, tenuto,
// marcato). Every gesture or key is ONE edit through the roll's edit path; nothing is written while dragging.
// Reserved controllers (production export policy) cannot be chosen. Not wired into MainWindow.
#include <QWidget>
#include <optional>
#include <vector>

#include "midigenesis/pianoroll/expression.h"

namespace mg::gui {

class LayeredRollWidget;

class ExpressionLaneWidget : public QWidget {
    Q_OBJECT
public:
    explicit ExpressionLaneWidget(QWidget* parent = nullptr);

    void attachRoll(LayeredRollWidget* roll);
    // Refuses reserved / out-of-range controllers (the lane stays unchanged) with the policy message.
    Status setLane(const mg::roll::ExpressionLane& lane);
    const mg::roll::ExpressionLane& lane() const { return lane_; }
    static std::vector<mg::roll::ExpressionLane> standardLanes();  // sustain, CC 1, CC 11, pitch bend, pressure, articulation
    StableId track() const;  // the roll's active track
    std::vector<mg::roll::LaneValue> values() const;
    const std::vector<mg::roll::LaneValue>& preview() const { return preview_; }
    bool drawing() const { return drag_.has_value(); }
    QString statusText() const { return status_; }
    QSize sizeHint() const override { return {900, 80}; }

signals:
    void statusChanged(const QString& text);

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* e) override;
    void mouseMoveEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;
    void focusOutEvent(QFocusEvent* e) override;
    void hideEvent(QHideEvent* e) override;

private:
    struct Drag {
        Tick t0 = 0, t1 = 0;
        int v0 = 0, v1 = 0;
        bool erase = false;
        bool ramp = false;  // MG-1533: Shift-drag, every grid step kept
    };
    LayeredRollWidget* roll_ = nullptr;
    std::vector<QMetaObject::Connection> conns_;
    mg::roll::ExpressionLane lane_ = mg::roll::controllerLane(11);
    std::optional<Drag> drag_;
    std::vector<mg::roll::LaneValue> preview_;
    QString status_;
    void setStatus(const QString& s);
    void cancelDrag();
    void updatePreview();
    Tick tickAt(std::int64_t x) const;
    std::function<Tick(Tick)> gridNext() const;
    void updateAccessibleText();
};

}  // namespace mg::gui
