#pragma once
// Layered piano roll keyboard (MG-416). A vertical 128-key piano keyboard shown beside a LayeredRollWidget:
// - geometry comes from the Qt-free mg::roll::keyboardLayout over the roll's viewport (no own scroll state), so key
//   rows always equal the roll's pitch rows; the wheel scrolls the roll;
// - labels use a selectable middle-C convention (context menu "Middle C label"; C4 default); view state only;
// - pointer and keyboard audition go through mg::roll::KeyAudition and a replaceable AuditionOutput (MG-520 connects
//   the active track's instrument); Escape, focus loss, hide, leaving the strip and destruction stop the note.
// Not wired into MainWindow. Nothing here changes the song, the selection or any file.
#include <QWidget>

#include "midigenesis/pianoroll/drums.h"
#include "midigenesis/pianoroll/keyboard.h"

class QMenu;
class QPainter;
class QActionGroup;

namespace mg::gui {

class LayeredRollWidget;

class PianoKeyboardWidget : public QWidget {
    Q_OBJECT
public:
    explicit PianoKeyboardWidget(QWidget* parent = nullptr);
    ~PianoKeyboardWidget() override;

    // Follows `roll`'s viewport (rows, scroll) and scrolls it on wheel/focus moves. nullptr detaches.
    void attachRoll(LayeredRollWidget* roll);
    LayeredRollWidget* roll() const { return roll_; }
    // The audition output must outlive this widget or be detached (setAuditionOutput(nullptr)) first.
    void setAuditionOutput(mg::roll::AuditionOutput* out);
    const mg::roll::KeyAudition& audition() const { return audition_; }
    void setMiddleC(mg::roll::MiddleC mc);
    mg::roll::MiddleC middleC() const { return middleC_; }
    int focusedPitch() const { return focused_; }
    void setFocusedPitch(int pitch);  // clamps to 0..127, scrolls the roll so the key is visible
    QString statusText() const { return status_; }
    QMenu* settingsMenu() const { return menu_; }
    mg::roll::Viewport viewport() const;  // roll's viewport with this widget's height (or a default when detached)
    mg::roll::KeyboardLayout currentLayout() const { return mg::roll::keyboardLayout(viewport(), middleC_); }
    // MG-426: drum lanes. An attached roll pushes its presentation (active track's channel); drum lanes replace the
    // piano keys (GM percussion names, flat rows, no black keys); piano keys and pitch view keep the MG-416 layout.
    void setLanePresentation(const mg::roll::LanePresentation& p);
    const mg::roll::LanePresentation& lanePresentation() const { return lanes_; }
    bool drumLanes() const { return lanes_.kind == mg::roll::LaneMode::DrumLanes; }
    mg::roll::DrumLaneLayout currentLaneLayout() const { return mg::roll::drumLaneLayout(viewport()); }
    QSize sizeHint() const override { return {64, 400}; }

signals:
    void statusChanged(const QString& text);

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* e) override;
    void mouseMoveEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void wheelEvent(QWheelEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;
    void keyReleaseEvent(QKeyEvent* e) override;
    void focusInEvent(QFocusEvent* e) override;
    void focusOutEvent(QFocusEvent* e) override;
    void hideEvent(QHideEvent* e) override;
    void contextMenuEvent(QContextMenuEvent* e) override;

private:
    enum class Source : std::uint8_t { None, Pointer, Key };
    LayeredRollWidget* roll_ = nullptr;
    QMetaObject::Connection rollConn_;
    QMetaObject::Connection laneConn_;
    mg::roll::LanePresentation lanes_;
    mg::roll::KeyAudition audition_;
    mg::roll::MiddleC middleC_ = mg::roll::MiddleC::C4;
    int focused_ = 60;
    int pointerY_ = 0;
    Source source_ = Source::None;
    QString status_;
    QMenu* menu_ = nullptr;
    QActionGroup* middleGroup_ = nullptr;
    void startAudition(int pitch, Source src);
    void stopAudition();  // cancel (Escape, focus loss, hide)
    void setStatus(const QString& s);
    void updateAccessibleText();
    void scrollRollBy(std::int64_t dy);
    void paintDrumLanes(QPainter& p);
    QString rowName(int pitch) const;  // drum lane label or piano key label
    void onRollViewportChanged();
};

}  // namespace mg::gui
