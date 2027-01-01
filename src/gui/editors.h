#pragma once
// Editing widgets (MG-109 timeline, MG-110 piano roll, MG-111 chord editor, MG-112 track controls).
#include <QAbstractButton>
#include <QTableWidget>
#include <QWidget>

#include "document.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/pianoroll/palette.h"

class QLabel;

namespace mg::gui {

// MG-142: Qt 6.8 exposes a table's "select all" corner button to accessibility with no name; give it one.
inline void nameTableCornerButton(QTableView* table) {
    for (QAbstractButton* b : table->findChildren<QAbstractButton*>(QString(), Qt::FindDirectChildrenOnly))
        if (b->inherits("QTableCornerButton") && b->accessibleName().isEmpty()) b->setAccessibleName(QObject::tr("Select all cells"));
}

class TimelineWidget : public QWidget {
    Q_OBJECT
public:
    explicit TimelineWidget(StudioDocument* doc, QWidget* parent = nullptr);
    double pixelsPerBar() const { return pxPerBar_; }
    void setPixelsPerBar(double px);          // zoom
    int scrollX() const { return scroll_; }
    void setScrollX(int x);
    double tickToX(Tick t) const;
    Tick xToTick(double x) const;
    Tick selectionStart() const { return selA_; }
    Tick selectionEnd() const { return selB_; }
    void setSelection(Tick a, Tick b);
    std::vector<Tick> markers() const { return markers_; }
    void addMarker(Tick t) { markers_.push_back(t); update(); }
    QSize sizeHint() const override { return {900, 160}; }

signals:
    void selectionChanged(Tick a, Tick b);

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void wheelEvent(QWheelEvent*) override;
    void keyPressEvent(QKeyEvent*) override;
    void focusInEvent(QFocusEvent* e) override { QWidget::focusInEvent(e); update(); }    // MG-528: repaint focus outline
    void focusOutEvent(QFocusEvent* e) override { QWidget::focusOutEvent(e); update(); }

private:
    StudioDocument* doc_;
    double pxPerBar_ = 24.0;
    int scroll_ = 0;
    Tick selA_ = 0, selB_ = 0, anchor_ = 0;
    std::vector<Tick> markers_;
    Tick beatSnap(Tick t) const;
};

class PianoRollWidget : public QWidget {
    Q_OBJECT
public:
    explicit PianoRollWidget(StudioDocument* doc, QWidget* parent = nullptr);
    void setTrack(StableId id);
    StableId track() const { return track_; }
    void setSnap(Tick s) { snap_ = s; }
    Tick snap() const { return snap_; }
    double pxPerTick() const { return pxPerTick_; }
    int noteHeight() const { return noteH_; }
    int topPitch() const { return topPitch_; }  // MG-520: the keyboard strip follows the roll rows
    QPointF notePos(Tick t, int pitch) const;   // top-left of a note cell
    StableId selected() const { return selected_; }
    void select(StableId id) { selected_ = id; update(); }
    QString lastError() const { return lastError_; }
    QSize sizeHint() const override { return {900, 400}; }
    // MG-568 follow-up (KJ-F1/F2): the MG-530 keyboard model of the layered roll. Ctrl+Right/Left move the note cursor
    // through the active track's notes in time order (start, then pitch descending; stops at the ends), Ctrl+Up/Down
    // within a chord (same start); the cursor note is the selection that the note keys act on; Esc clears it.
    // Alt+Down/Alt+Up switch to the next/previous editable (unlocked) track in song order, wrapping.
    bool moveCursor(int step);       // +1 / -1 in time order
    bool moveCursorInChord(int step);  // +1 higher / -1 lower pitch at the same start
    bool switchActiveTrack(int step);

signals:
    void activeTrackChanged(StableId id);  // a keyboard track switch (not emitted by setTrack)

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override;
    void mouseDoubleClickEvent(QMouseEvent*) override;
    void keyPressEvent(QKeyEvent*) override;
    void focusInEvent(QFocusEvent* e) override { QWidget::focusInEvent(e); update(); }    // MG-528: repaint focus outline
    void focusOutEvent(QFocusEvent* e) override { QWidget::focusOutEvent(e); update(); }

private:
    StudioDocument* doc_;
    StableId track_ = 0, selected_ = 0;
    Tick snap_ = 120;
    double pxPerTick_ = 0.1;
    int noteH_ = 8, topPitch_ = 108;
    enum class Drag { None, Move, Resize } drag_ = Drag::None;
    QPointF pressPos_;
    QString lastError_;
    // Tie rule (MG-2558): a note covers the half-open span from its start to its end; the pointer's logical position
    // (as it is, fractional at a fractional display scale) belongs to the note whose span contains it, so the exact
    // boundary of two adjacent notes belongs to the later one.
    const Note* hit(QPointF p, bool* nearEdge) const;
    Tick xToTick(double x) const { return static_cast<Tick>(x / pxPerTick_); }
    int yToPitch(double y) const { return topPitch_ - static_cast<int>(y / noteH_); }
    void applyEdit(const QString& label, const std::function<Status(Composition&)>& op);
};

class ChordEditor : public QTableWidget {
    Q_OBJECT
public:
    explicit ChordEditor(StudioDocument* doc, QWidget* parent = nullptr);
    void refresh();
    edit::Region lastAuthorizedRegion() const { return region_; }
    QString lastError() const { return error_; }

signals:
    void regenerationAuthorized(int startBar, int endBar);

private:
    StudioDocument* doc_;
    edit::Region region_;
    QString error_;
    bool updating_ = false;
};

class TrackPanel : public QTableWidget {
    Q_OBJECT
public:
    explicit TrackPanel(StudioDocument* doc, QWidget* parent = nullptr);
    void refresh();
    QString lastError() const { return lastError_; }  // MG-520: e.g. a refused program change on a locked track
    // MG-529: palette theme for the track colour swatch and the spoken colour words (follows MainWindow::applyTheme).
    void setColorTheme(roll::Theme t);
    roll::Theme colorTheme() const { return colorTheme_; }
    enum Column { Name, Role, Mute, Solo, Lock, Program, Channel, ColumnCount };

signals:
    void trackActivated(StableId id);

protected:
    void resizeEvent(QResizeEvent* e) override;

private:
    void fitTextColumns();  // MG-2432: the name and role columns leave room for Mute, Solo and Lock
    StudioDocument* doc_;
    bool updating_ = false;
    bool fitting_ = false;
    bool ownWidths_ = false;
    QString lastError_;
    roll::Theme colorTheme_ = roll::Theme::Light;
};

}  // namespace mg::gui
