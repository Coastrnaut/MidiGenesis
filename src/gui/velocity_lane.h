#pragma once
// Layered piano roll velocity lane (MG-423). A strip under a LayeredRollWidget with one bar per visible note at its
// start (the roll's horizontal zoom and scroll), height = velocity 1..127. Selected bars: solid fill + thick outline;
// editable: solid; context (tracks outside the edit scope) and locked: diagonal pattern, never editable.
// Mouse: drag a bar vertically (a selected bar moves the whole selection; differences kept, stops at 1/127; Alt: each
// note to its own limit); Shift-drag draws a ramp line across the selection. Keys (lane focused): Up/Down +-1 (Shift
// +-10), R ramp first-to-last by time, Shift+R by the order of the notes (MG-1560), E and Shift+E show that ramp without
// applying it (MG-1556: Enter applies it, Escape, a new selection or another song state drops it), Home/End focus the previous/next bar, Escape cancels. Every completed gesture or key is
// ONE VelocityValues edit through the roll's edit path (LayeredRollWidget::submitEdit); nothing is written while
// dragging. The dragged note is auditioned at its previewed velocity through a replaceable AuditionOutput (studio: the
// MG-421 TransportAuditionOutput); release, cancel, focus loss, hide and destruction stop it.
// Not wired into MainWindow. The lane never changes notes other than through the roll's edit path.
#include <QImage>
#include <QStringList>
#include <QWidget>
#include <optional>
#include <vector>

#include "midigenesis/pianoroll/velocity.h"

namespace mg::gui {

class LayeredRollWidget;

class PixelTarget;
class VelocityLaneWidget : public QWidget {
    Q_OBJECT
public:
    explicit VelocityLaneWidget(QWidget* parent = nullptr);
    ~VelocityLaneWidget() override;

    void attachRoll(LayeredRollWidget* roll);  // nullptr detaches
    LayeredRollWidget* roll() const { return roll_; }
    // The output must outlive this widget or be detached first (setAuditionOutput(nullptr)).
    void setAuditionOutput(mg::roll::AuditionOutput* out) { audition_.setOutput(out); }
    std::vector<mg::roll::VelocityBar> bars() const;
    const mg::roll::VelocityLaneGesture& gesture() const { return gesture_; }
    const mg::roll::VelocityAudition& audition() const { return audition_; }
    QString statusText() const { return status_; }
    StableId focusedNote() const { return focus_; }
    const std::optional<mg::roll::NoteEdit>& heldRamp() const { return held_; }
    // MG-1556: "C4: 40 to 52" for every note that a drag, a drawn ramp or a shown ramp would change.
    QStringList changeLines() const;
    QSize sizeHint() const override { return {900, 96}; }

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
    // Draws the lane on `p`; with `pixels`, the picture `p` is open on, the bars are filled there directly.
    void paintLane(QPainter& p, const std::vector<mg::roll::NoteVelocity>& shown, PixelTarget* pixels);
    QImage frame_;  // MG-3081: the last painted picture, reused for its memory
    LayeredRollWidget* roll_ = nullptr;
    std::vector<QMetaObject::Connection> conns_;
    mg::roll::VelocityLaneGesture gesture_;
    mg::roll::VelocityAudition audition_;
    std::optional<std::vector<StableId>> preSelection_;  // restored when a drag that changed the selection is cancelled
    int pressPitch_ = -1;
    StableId focus_ = 0;
    QString status_;
    std::optional<mg::roll::NoteEdit> held_;  // MG-1556: the shown ramp, exactly what Enter applies
    void dropHeld();
    std::vector<mg::roll::NoteVelocity> shownValues() const;
    void setStatus(const QString& s);
    void cancelGesture();
    void submit(const mg::roll::NoteEdit& edit);
    std::vector<mg::roll::NoteTarget> editableSelection() const;
    void updateAccessibleText();
};

}  // namespace mg::gui
