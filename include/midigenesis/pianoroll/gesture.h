#pragma once
// Layered piano roll: gesture controller (MG-413 focus mode; extended by MG-414 and MG-415). Qt-free, part of mg_core.
// Turns pointer and key input into selection changes and at most one NoteEdit per completed gesture. Drag state is
// transient (a preview); nothing is written while the pointer moves. Only notes of tracks in the current EditScope can
// be selected or edited; a gesture on a context (ghost) note is refused with a message naming its track.
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/pianoroll/edit.h"
#include "midigenesis/pianoroll/hittest.h"
#include "midigenesis/pianoroll/scene.h"
#include "midigenesis/pianoroll/select.h"
#include "midigenesis/pianoroll/snap.h"
#include "midigenesis/pianoroll/viewport.h"

namespace mg::roll {

// MG-415: one candidate of an overlap pick list.
struct PickEntry {
    StableId noteId = 0;
    StableId trackId = 0;
    std::string text;  // "Note <id>, track <track>, C4 (60), ticks <start>-<end>, velocity <v>"
    bool operator==(const PickEntry&) const = default;
};

std::string pitchName(int pitch);                  // 60 -> "C4", 61 -> "C#4", 0 -> "C-1", 127 -> "G9"
std::string describeCandidate(const NoteItem& n);  // PickEntry text

struct GestureResult {
    // Ambiguous (MG-415): two or more editable candidates under the pointer and none selected; `picks` lists them,
    // front-most first. No press state is kept, so the following move/release cannot edit.
    enum class Kind : std::uint8_t { None, SelectionChanged, Edit, Refused, Ambiguous };
    Kind kind = Kind::None;
    NoteEdit edit;        // Kind::Edit
    std::string code;     // Kind::Refused: pianoroll.no_edit_scope | track_locked | ghost_not_editable | note_locked | empty_selection
    std::string message;  // human-readable reason (also for the status line)
    std::vector<PickEntry> picks;  // Kind::Ambiguous
    bool chose = false;  // MG-4079: the person selected something, also when that was selected already (Kind::None)
};

// MG-420 draw tool.
enum class RollTool : std::uint8_t { Select, Draw };
struct DrawPreview {
    bool active = false;
    StableId trackId = 0;
    Tick start = 0, duration = 0, minDuration = 0;
    int pitch = 60, velocity = 100;
};

// MG-421: the axis a constrained move is limited to (None = free move or not a move).
enum class Axis : std::uint8_t { None, Time, Pitch };

struct DragPreview {
    bool active = false;
    EditKind kind = EditKind::Move;  // Move, Resize (end handle) or ResizeStart (start handle, MG-421)
    Tick deltaTick = 0;              // Move, ResizeStart
    int deltaPitch = 0;
    Tick deltaDuration = 0;
    Axis axis = Axis::None;
    std::vector<StableId> notes;  // ascending
};

// MG-421 status / accessible text of a drag preview: "Move 3 notes: +480 ticks, -2 semitones[, time only|, pitch
// only]", "Resize end of 1 note: +120 ticks", "Resize start of 2 notes: -240 ticks"; empty when inactive.
std::string describePreview(const DragPreview& p);

class RollGesture {
public:
    static constexpr int kDragThresholdPx = 3;

    // Replaces the scope (focus or multi-track) and drops selected notes outside it; cancels a drag.
    void setScope(EditScope scope);
    const EditScope& scope() const { return scope_; }
    const std::vector<NoteTarget>& selection() const { return selection_; }  // ascending note ID
    std::vector<StableId> selectedIds() const;
    // MG-1503: the pitch rows that the view shows (Viewport::rows). A note without a row cannot be selected; selected ones
    // and the note cursor are dropped. Returns true when that changed the selection. `scene` may be null (no song).
    bool setShownRows(const Scene* scene, const std::vector<int>& rows);
    // Drops selected notes that no longer exist, moved to another track, left the scope or have no row in the view.
    void syncSelection(const Scene& scene);

    GestureResult press(const Scene& scene, const LayerOrder& order, const Viewport& vp, std::int64_t x, std::int64_t y,
                        bool additive = false);
    void move(const Scene& scene, const Viewport& vp, std::int64_t x, std::int64_t y);  // preview only
    GestureResult release(const Scene& scene, const Viewport& vp, std::int64_t x, std::int64_t y);
    // Abandons a press, drag, lasso or drawing; never an edit. MG-421: a cancelled note press or drag restores the
    // selection from before the press; returns true when that changed the selection.
    bool cancel();
    // MG-421: Shift held during a move drag limits it to the axis with the larger pixel displacement since the press
    // (ties: time), re-evaluated on every move; releasing restores the free move. No effect on resizes.
    void setConstrain(bool held) { constrain_ = held; }
    bool constrained() const { return constrain_; }
    // MG-1564: a move drag keeps the axis in which it first went kAxisPx pixels (ties: time) until the release, with or
    // without Shift. Off at first. No effect on resizes.
    static constexpr int kAxisPx = 6;
    void setFirstAxisLock(bool on) { firstAxisLock_ = on; }
    bool firstAxisLock() const { return firstAxisLock_; }
    // MG-421 keyboard edge resizing: moves the selection's start or end edge by `steps` grid positions of the anchor
    // (earliest start, ties lowest ID; one beat per step without snapping), clamped to the song range. One Resize /
    // ResizeStart edit, None when nothing changes, Refused (pianoroll.edit_nonpositive_length) when a selected note
    // would become shorter than one tick, pianoroll.empty_selection without a selection.
    enum class Edge : std::uint8_t { Start, End };
    GestureResult resizeEdge(const Scene& scene, Edge edge, int steps);
    GestureResult deleteSelection();
    // The refusal of a command that changes the selected notes when none is selected: pianoroll.track_locked when nothing can be
    // edited because of a lock (MG-5334), else pianoroll.empty_selection.
    GestureResult refuseWithoutSelection() const;
    // MG-414 keyboard paths: each call yields at most one edit (clamped like drags); None when it would change nothing.
    GestureResult selectAll(const Scene& scene);                // every unlocked note of the scope's tracks that has a row
    GestureResult nudge(const Scene& scene, Tick deltaTick, int deltaPitch);
    GestureResult changeVelocity(const Scene& scene, int deltaVelocity);

    // MG-417 grid snapping. With snapping active (snapActive(settings, override)) a drag puts the pressed note's start
    // (Move) or end (Resize; at least one grid step long) on the grid position nearest to its original value plus the
    // total pointer displacement; the whole selection moves by the same delta. `map` must outlive the gesture use.
    void setSnap(const SnapSettings& settings, const TimeMap* map);
    void setSnapOverride(bool held) { snapOverride_ = held; }  // Alt held: inverts snapping for this gesture
    const SnapSettings& snapSettings() const { return snap_; }
    bool snapping() const { return snapMap_ != nullptr && snapActive(snap_, snapOverride_); }
    // Moves the selection by `steps` grid positions of its anchor (earliest start; ties lowest ID). None when it would
    // change nothing. Without an active snap the step is one beat (as nudge()).
    GestureResult nudgeGrid(const Scene& scene, int steps);

    // MG-419 selection tools. Modifiers for the next press: Shift adds (a note click adds without dragging; a lasso adds),
    // Alt on empty space selects a time range; `additive` (Ctrl) toggles. A press on empty space starts a lasso (a
    // plain press clears the selection first, as before); release applies it (no change for a drag under the threshold).
    void setSelectModifiers(bool shift, bool alt) { shift_ = shift; alt_ = alt; }
    bool marqueeActive() const { return state_ == State::Marquee; }
    bool marqueeIsRange() const { return marqueeRange_; }
    PixelRect marqueeRect() const;  // normalised, inclusive of both corner pixels
    // Keyboard paths (each returns SelectionChanged or None; never an edit).
    GestureResult stepCursor(const Scene& scene, CursorStep step, bool extend);  // Ctrl(+Shift)+arrows
    GestureResult toggleCursor(const Scene& scene);                              // Ctrl+Space
    GestureResult extendCursorTo(const Scene& scene, bool first);                // Ctrl+Shift+Home/End
    GestureResult clearSelection();                                              // Escape
    GestureResult selectIds(const Scene& scene, const std::vector<StableId>& ids, SelectMode mode,
                            IdSelection* report = nullptr);
    StableId cursor() const { return cursor_; }
    // MG-1565: puts the note cursor on `noteId` when it is shown and in the scope (selection unchanged); None otherwise.
    GestureResult focusNote(const Scene& scene, StableId noteId);

    // MG-1560: the time range, set by Alt and dragging over empty space. extendTimeRange moves its end by `steps` grid
    // positions (one beat each without snapping), also where no note is, and selects the notes that start in it. Without a
    // range it starts from the span of the selection; refused (pianoroll.no_time_range) when there is neither. It stays at
    // least one step long. Escape (clearSelection) and a plain press on empty space remove it.
    TickRange timeRange() const { return timeRange_; }
    GestureResult extendTimeRange(const Scene& scene, int steps);
    // MG-1560: the length of the note that was moved or resized last, which a new note takes over; 0 = the grid step.
    Tick lastLength() const { return lastLength_; }

    // MG-420 draw tool. In Draw mode a press that does not hit an editable note of the scope starts a new note in the
    // active track (refused when that track is not in the scope: locked, hidden, not editable, ...); moves preview
    // the length; release yields exactly one Create edit; cancel (Escape, focus loss, leaving the pitch range) none.
    void setTool(RollTool t) { cancel(); tool_ = t; }
    RollTool tool() const { return tool_; }
    void setActiveTrack(StableId trackId) { activeTrack_ = trackId; }
    StableId activeTrack() const { return activeTrack_; }
    int defaultVelocity() const { return defaultVelocity_; }
    void setDefaultVelocity(int v) { defaultVelocity_ = v < 1 ? 1 : v > 127 ? 127 : v; }
    const DrawPreview& drawPreview() const { return draw_; }
    bool drawing() const { return state_ == State::Drawing; }
    GestureResult createAtCursor(const Scene& scene, const Viewport& vp);  // Ctrl+Enter

    // MG-415 overlap pick list. setScope/syncSelection/cancelPick close it; nothing here edits the song.
    bool picking() const { return !picks_.empty(); }
    const std::vector<PickEntry>& pickList() const { return picks_; }
    std::size_t pickIndex() const { return pickIndex_; }
    void cyclePick(int step);  // wraps
    void pickFirst();
    void pickLast();
    GestureResult acceptPick(const Scene& scene);  // selects the highlighted entry (toggles for an additive press)
    GestureResult pickNote(const Scene& scene, StableId noteId);
    void cancelPick();

    bool pressed() const { return state_ != State::Idle; }
    bool dragging() const { return state_ == State::Dragging; }
    const DragPreview& preview() const { return preview_; }
    StableId pressedNote() const { return pressNote_; }  // MG-1560: the note the drag started on
    // Another song was opened. Notes are numbered anew in every song, so nothing that was chosen by number may stay: the
    // selection, the cursor, a held gesture, the time range and the last length go. True when notes were selected.
    bool forgetSong();

private:
    enum class State : std::uint8_t { Idle, Pressed, Dragging, Marquee, Drawing };
    State state_ = State::Idle;
    EditScope scope_;
    std::vector<int> rows_;  // MG-1503; empty = all pitches are shown
    std::vector<NoteTarget> selection_;
    std::vector<NoteTarget> preSelection_;  // MG-421: selection before the current note press (restored on cancel)
    bool constrain_ = false;
    bool firstAxisLock_ = false;
    Axis firstAxis_ = Axis::None;  // MG-1564: of the drag in progress, once it is known
    void reset();  // ends any gesture state without restoring the selection (completed gestures)
    DragPreview preview_;
    EditKind pressKind_ = EditKind::Move;
    [[maybe_unused]] bool additive_ = false;
    StableId pressNote_ = 0;
    std::int64_t pressX_ = 0, pressY_ = 0;
    std::vector<PickEntry> picks_;
    std::size_t pickIndex_ = 0;
    bool pickAdditive_ = false;
    std::int64_t pickX_ = 0, pickY_ = 0;
    bool shift_ = false, alt_ = false;
    bool marqueeRange_ = false;
    SelectMode marqueeMode_ = SelectMode::Replace;
    std::vector<NoteTarget> marqueeBase_;
    std::int64_t curX_ = 0, curY_ = 0;
    StableId cursor_ = 0;
    RollTool tool_ = RollTool::Select;
    StableId activeTrack_ = 0;
    int defaultVelocity_ = 100;
    DrawPreview draw_{};
    TickRange timeRange_{};
    Tick lastLength_ = 0;
    void rememberLength(const Scene& scene, StableId note, const NoteEdit& edit);
    GestureResult startDraw(const Scene& scene, const Viewport& vp, std::int64_t x, std::int64_t y);
    GestureResult refuseDraw() const;
    SnapSettings snap_{};
    const TimeMap* snapMap_ = nullptr;
    bool snapOverride_ = false;
    void select(NoteTarget t, bool additive);
    NoteEdit makeEdit(EditKind kind) const;
};

// Rectangles of the selected notes at their previewed position/length (for the Overlay layer).
std::vector<PixelRect> previewRects(const Scene& scene, const Viewport& vp, const DragPreview& preview);

}  // namespace mg::roll
