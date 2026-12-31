#pragma once
// Layered piano roll: velocity lane (MG-423). Qt-free, part of mg_core.
// One bar per visible note at its start, height = velocity 1..127. Dragging a bar previews and, on release, yields ONE
// VelocityValues edit (through the roll's EditSink: one undo step; one workspace version in workspace mode); ramps set
// time-linear velocities across the selection. Only velocity ever changes: IDs, track, start, length, pitch and
// articulation are untouched. VelocityAudition re-sounds the dragged note at its previewed velocity through the MG-416
// AuditionOutput seam (note-off before each re-trigger; silent at the end).
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/pianoroll/edit.h"
#include "midigenesis/pianoroll/hittest.h"
#include "midigenesis/pianoroll/keyboard.h"
#include "midigenesis/pianoroll/scene.h"
#include "midigenesis/pianoroll/viewport.h"

namespace mg::roll {

inline constexpr int kVelocityHitPx = 3;
inline constexpr int kMinVelocity = 1;
inline constexpr int kMaxVelocity = 127;

// Lane mapping for a lane `height` pixels tall (>= 2): velocity 127 at y = 0, 1 at y = height - 1; monotonic; exact
// round trip laneValueAt(laneY(v, h), h) == v for h >= 127. laneValueAt clamps y into the lane.
int laneY(int velocity, int height);
int laneValueAt(std::int64_t y, int height);

struct VelocityBar {
    StableId noteId = 0;
    StableId trackId = 0;
    std::int64_t x = 0;  // viewport x of the note start
    int velocity = 100;
    bool editable = false;  // track in the edit scope, note and track unlocked
    bool selected = false;
    bool context = false;   // track outside the edit scope (ghost)
    bool operator==(const VelocityBar&) const = default;
};

// Bars of the visible layers' notes whose start lies inside the viewport (paint order: layer order, then note order).
std::vector<VelocityBar> velocityBars(const Scene& scene, const LayerOrder& order, const Viewport& vp, const EditScope& scope,
                                      const std::vector<StableId>& selectedAscending);
// The editable bar within kVelocityHitPx of x: selected first, then nearer, then lower note ID; nullptr if none.
const VelocityBar* velocityBarAt(const std::vector<VelocityBar>& bars, std::int64_t x);

// New values of `targets` moved by `delta`: group mode limits delta so no note leaves 1..127 (differences kept);
// perNote clamps each note. One entry per existing target, in target order.
std::vector<NoteVelocity> velocityDelta(const Scene& scene, const std::vector<NoteTarget>& targets, int delta, bool perNote);
// Notes of `targets` whose start lies between t0 and t1 (inclusive) get v0 + (v1 - v0) * (start - t0) / (t1 - t0),
// rounded half away from zero (exact integers), clamped to 1..127; t0 == t1 gives v1. In target order.
std::vector<NoteVelocity> rampVelocities(const Scene& scene, const std::vector<NoteTarget>& targets, Tick t0, int v0, Tick t1, int v1);
// Ramp from the earliest selected note's velocity to the latest one's (ties: lower ID first / higher ID last).
std::vector<NoteVelocity> rampSelection(const Scene& scene, const std::vector<NoteTarget>& targets);
// MG-1560: the same ends, but equal steps from note to note instead of by time. Order: start, then pitch (the lower note
// of a chord first), then ID. In that order.
std::vector<NoteVelocity> rampByNoteOrder(const Scene& scene, const std::vector<NoteTarget>& targets);
// MG-1556: what a VelocityValues edit changes, one line per note in its order: "C4: 40 to 52".
std::vector<std::string> velocityChangeLines(const Scene& scene, const NoteEdit& edit);
// A VelocityValues edit for the values that differ from the scene (targets empty when nothing changes).
NoteEdit velocityEdit(const Scene& scene, const std::vector<NoteTarget>& targets, const std::vector<NoteVelocity>& values,
                      const std::string& scopeToken);

class VelocityLaneGesture {
public:
    enum class Mode : std::uint8_t { Idle, Drag, Ramp };
    // Drag of `pressNote`'s bar; `targets` are the notes that move together (the selection, or just the pressed note).
    void beginDrag(const Scene& scene, std::vector<NoteTarget> targets, StableId pressNote, std::int64_t y, int height,
                   std::string scopeToken);
    // Ramp line starting at (x, y); targets = the selection.
    void beginRamp(const Scene& scene, std::vector<NoteTarget> targets, const Viewport& vp, std::int64_t x, std::int64_t y,
                   int height, std::string scopeToken);
    void setPerNote(bool perNote) { perNote_ = perNote; }  // Alt during a drag
    // Preview only (nothing is written). Returns true when the pressed note's previewed velocity changed.
    bool move(const Scene& scene, const Viewport& vp, std::int64_t x, std::int64_t y);
    // Ends the gesture: at most one edit (nullopt when nothing changes).
    std::optional<NoteEdit> release(const Scene& scene, const Viewport& vp, std::int64_t x, std::int64_t y);
    void cancel();
    Mode mode() const { return mode_; }
    StableId pressNote() const { return pressNote_; }
    int pressValue() const { return pressValue_; }  // previewed velocity of the pressed note (drag)
    const std::vector<NoteVelocity>& preview() const { return preview_; }
    std::string describe() const;  // "Velocity of 3 notes: -9 (now 51)" / "Ramp 4 notes: 40 to 100"

private:
    Mode mode_ = Mode::Idle;
    std::vector<NoteTarget> targets_;
    StableId pressNote_ = 0;
    std::int64_t pressX_ = 0, pressY_ = 0;
    int height_ = 2;
    bool perNote_ = false;
    int pressValue_ = 0, delta_ = 0;
    int rampV0_ = 0, rampV1_ = 0;
    std::string scopeToken_;
    std::vector<NoteVelocity> preview_;
};

// Single-voice audition of a velocity change through an AuditionOutput (MG-416 seam).
class VelocityAudition {
public:
    VelocityAudition() = default;
    VelocityAudition(const VelocityAudition&) = delete;
    VelocityAudition& operator=(const VelocityAudition&) = delete;
    ~VelocityAudition() { stop(); }
    void setOutput(AuditionOutput* out) {
        stop();
        out_ = out;
    }
    // Sounds `pitch` at `velocity`; re-triggers (note-off first) only when pitch or velocity differ from what sounds.
    void play(int pitch, int velocity);
    void stop();
    int sounding() const { return pitch_; }  // -1 when silent
    int velocity() const { return velocity_; }
    AuditionOutput* output() const { return out_; }  // MG-4489: which output it sounds through

private:
    AuditionOutput* out_ = nullptr;
    int pitch_ = -1, velocity_ = 0;
};

}  // namespace mg::roll
