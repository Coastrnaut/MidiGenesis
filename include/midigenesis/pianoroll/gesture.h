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
#include "midigenesis/pianoroll/viewport.h"

namespace mg::roll {

struct GestureResult {
    enum class Kind : std::uint8_t { None, SelectionChanged, Edit, Refused };
    Kind kind = Kind::None;
    NoteEdit edit;        // Kind::Edit
    std::string code;     // Kind::Refused: pianoroll.no_edit_scope | ghost_not_editable | note_locked | empty_selection
    std::string message;  // human-readable reason (also for the status line)
};

struct DragPreview {
    bool active = false;
    EditKind kind = EditKind::Move;
    Tick deltaTick = 0;
    int deltaPitch = 0;
    Tick deltaDuration = 0;
    std::vector<StableId> notes;  // ascending
};

class RollGesture {
public:
    static constexpr int kDragThresholdPx = 3;

    // Replaces the scope (focus or multi-track) and drops selected notes outside it; cancels a drag.
    void setScope(EditScope scope);
    const EditScope& scope() const { return scope_; }
    const std::vector<NoteTarget>& selection() const { return selection_; }  // ascending note ID
    std::vector<StableId> selectedIds() const;
    // Drops selected notes that no longer exist, moved to another track or left the scope.
    void syncSelection(const Scene& scene);

    GestureResult press(const Scene& scene, const LayerOrder& order, const Viewport& vp, std::int64_t x, std::int64_t y,
                        bool additive = false);
    void move(const Scene& scene, const Viewport& vp, std::int64_t x, std::int64_t y);  // preview only
    GestureResult release(const Scene& scene, const Viewport& vp, std::int64_t x, std::int64_t y);
    void cancel();  // abandons a press or drag; no edit
    GestureResult deleteSelection();
    // MG-414 keyboard paths: each call yields at most one edit (clamped like drags); None when it would change nothing.
    GestureResult selectAll(const Scene& scene);                // every unlocked note of the scope's tracks
    GestureResult nudge(const Scene& scene, Tick deltaTick, int deltaPitch);
    GestureResult changeVelocity(const Scene& scene, int deltaVelocity);

    bool pressed() const { return state_ != State::Idle; }
    bool dragging() const { return state_ == State::Dragging; }
    const DragPreview& preview() const { return preview_; }

private:
    enum class State : std::uint8_t { Idle, Pressed, Dragging };
    State state_ = State::Idle;
    EditScope scope_;
    std::vector<NoteTarget> selection_;
    DragPreview preview_;
    EditKind pressKind_ = EditKind::Move;
    bool additive_ = false;
    StableId pressNote_ = 0;
    std::int64_t pressX_ = 0, pressY_ = 0;
    void select(NoteTarget t, bool additive);
    NoteEdit makeEdit(EditKind kind) const;
};

// Rectangles of the selected notes at their previewed position/length (for the Overlay layer).
std::vector<PixelRect> previewRects(const Scene& scene, const Viewport& vp, const DragPreview& preview);

}  // namespace mg::roll
