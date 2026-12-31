#pragma once
// Layered piano roll: edit scope and note edits (MG-413 focus mode, MG-414 explicit multi-track edit). Qt-free, mg_core.
// An EditScope names the tracks a gesture may change. Focus mode (default) = the active track only; multi-track mode =
// the tracks the musician explicitly enabled, minus hidden, non-editable and locked ones (listed with reasons).
// A NoteEdit is the one edit a completed gesture produces (never one per mouse event). validateEdit/applyEdit check
// every target note ID, its owning track, the scope (and its token), track and note locks and result ranges before
// any change; applyEdit is all-or-nothing on the given Composition. The undo snapshot belongs to the caller's
// transaction path (StudioDocument today; the workspace service of MG-327 through the EditSink seam).
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/pianoroll/hittest.h"

namespace mg::roll {

enum class EditMode : std::uint8_t { Focus, MultiTrack };

struct ScopeExclusion {
    StableId trackId = 0;
    std::string reason;  // hidden | not_editable | track_locked | unknown_track | not_enabled (multi) | no_active (focus)
    bool operator==(const ScopeExclusion&) const = default;
};

struct EditScope {
    EditMode mode = EditMode::Focus;
    std::vector<StableId> tracks;  // ascending; the only tracks an edit may change
    std::vector<ScopeExclusion> excluded;
    bool contains(StableId trackId) const;
    bool empty() const { return tracks.empty(); }
    // Canonical identity of the scope: "focus:<id>" or "multi:<id>,<id>,..." (ascending); "focus:" when empty.
    std::string token() const;
    bool operator==(const EditScope&) const = default;
};

// Focus mode: the active layer when it is visible, editable and its track is not locked; otherwise an empty scope with
// the reason (no_active, hidden, not_editable, track_locked, unknown_track).
EditScope focusScope(const Composition& song, const LayerOrder& order);

inline constexpr std::size_t kMaxEditTargets = 100'000;

// Timing (MG-417): sets each target's start and length to explicit values (quantize); one NoteTiming per target.
// Create (MG-420): adds new notes (`creations`, no targets); IDs are allocated from the song when applied.
// ResizeStart (MG-421): adds `deltaTick` to each target's start and subtracts it from its length (end fixed).
// VelocityValues (MG-423): sets each target's velocity to an explicit value (velocities[i] pairs with targets[i]).
// ArticulationSet (MG-424): sets `articulation` on every target (only articulation changes).
// PasteReplace (MG-3777): removes `targets` (may be empty) and adds `creations`, as one edit.
// PasteInsert (MG-3777): moves `targets` (may be empty) later by `deltaTick` (> 0) and adds `creations`, as one edit.
enum class EditKind : std::uint8_t { Move, Resize, Delete, Velocity, Timing, Create, ResizeStart, VelocityValues, ArticulationSet,
                                     PasteReplace, PasteInsert };

struct NoteTarget {
    StableId noteId = 0;
    StableId trackId = 0;  // owning track when the gesture started; re-verified on apply
    bool operator==(const NoteTarget&) const = default;
};

struct NoteTiming {
    StableId noteId = 0;
    Tick start = 0;
    Tick duration = 0;
    bool operator==(const NoteTiming&) const = default;
};

struct NoteVelocity {
    StableId noteId = 0;
    int velocity = 100;  // 1..127
    bool operator==(const NoteVelocity&) const = default;
};

struct NewNote {
    StableId trackId = 0;
    Tick start = 0;
    Tick duration = 0;
    int pitch = 60;
    int velocity = 100;
    Articulation articulation = Articulation::Normal;  // MG-422: kept by copy/paste (appended)
    int releaseVelocity = 0;  // MG-5324: kept by copy/paste; 0 = none, otherwise 1..127
    bool operator==(const NewNote&) const = default;
};

struct NoteEdit {
    EditKind kind = EditKind::Move;
    std::vector<NoteTarget> targets;
    Tick deltaTick = 0;       // Move, ResizeStart
    int deltaPitch = 0;       // Move
    Tick deltaDuration = 0;   // Resize
    int deltaVelocity = 0;    // Velocity
    std::vector<NoteTiming> timings;  // Timing: timings[i].noteId == targets[i].noteId
    std::vector<NewNote> creations;    // Create: notes to add (targets empty)
    std::vector<NoteVelocity> velocities;  // VelocityValues: velocities[i].noteId == targets[i].noteId
    Articulation articulation = Articulation::Normal;  // ArticulationSet
    bool isPrivate = false;   // MG-4340: the new notes come from private music; their range is marked
    std::string scopeToken;   // EditScope::token() the gesture was made in
    std::optional<std::string> source;  // MG-4036: a paste of notes from an imported song; the song takes it when it has none
    std::size_t trackCount() const;  // distinct target tracks
    std::string label() const;       // undo label, e.g. "Move 3 notes in 2 tracks"
    bool operator==(const NoteEdit&) const = default;
};

// Errors (first failing target reported in the message; song never changed):
// pianoroll.edit_empty, pianoroll.edit_too_large, pianoroll.edit_duplicate_target, pianoroll.edit_noop,
// pianoroll.scope_changed (token differs), pianoroll.out_of_scope, pianoroll.note_missing,
// pianoroll.note_track_mismatch, pianoroll.track_locked, pianoroll.note_locked, pianoroll.edit_out_of_range,
// pianoroll.edit_timing_mismatch (Timing: timings do not pair 1:1 with the targets),
// pianoroll.edit_nonpositive_length (MG-421: a Resize or ResizeStart would leave a note shorter than one tick),
// pianoroll.edit_velocity_mismatch / pianoroll.velocity_out_of_range (MG-423 VelocityValues: pairing, 1..127).
// applyEdit also refuses with pianoroll.region_locked (MG-3928) when the result would change material a region lock
// protects (MG-443, MG-1559), naming the locks; the song is unchanged.
// Create: pianoroll.edit_empty, pianoroll.edit_too_large, pianoroll.scope_changed, pianoroll.track_missing,
// pianoroll.out_of_scope, pianoroll.track_locked, pianoroll.create_out_of_range.
// PasteReplace / PasteInsert (MG-3777): the Create checks for `creations` (edit_empty when there are none), then for each
// target the Delete / Move checks (scope, note_missing, note_track_mismatch, track_locked, note_locked, edit_out_of_range);
// PasteInsert with deltaTick <= 0 is pianoroll.edit_out_of_range.
Status validateEdit(const Composition& song, const NoteEdit& edit, const EditScope& scope);
Status applyEdit(Composition& song, const NoteEdit& edit, const EditScope& scope);

// MG-414 explicit multi-track editing.
// Scope = the chosen tracks that exist, are visible, editable and unlocked; every other track is listed with a reason
// (not_chosen, hidden, not_editable, track_locked, unknown_track). Token "multi:<id>,<id>,..." ("multi:" when empty).
EditScope multiTrackScope(const Composition& song, const LayerOrder& order, const std::vector<StableId>& chosen);
// "Multi-track edit: 2 tracks: 1 A, 10 C. Not included: 6 B (not chosen), 15 D (hidden)." /
// "Focus edit: track 6 B." / "Nothing can be edited: <reason>."
std::string describeScope(const Composition& song, const EditScope& scope);
// "<label>: 3 in track 1 A, 2 in track 10 C" (tracks ascending).
std::string describeEdit(const Composition& song, const NoteEdit& edit);
// Error pianoroll.scope_unconfirmed when scope is MultiTrack, the edit touches more than one track and
// confirmedToken != scope.token(). Focus-mode and single-track edits never need confirmation.
Status checkBulkConfirmation(const NoteEdit& edit, const EditScope& scope, std::string_view confirmedToken);

// Seam for the durable workspace path (MG-327): the roll hands each completed gesture's edit to a sink. Today's GUI
// sink applies it through StudioDocument::apply (one undo step); the workspace service will implement the same
// interface with its revision transaction.
struct ExpressionEdit;  // MG-424, midigenesis/pianoroll/expression.h

class EditSink {
public:
    virtual ~EditSink() = default;
    virtual Status submit(const NoteEdit& edit, const EditScope& scope) = 0;
    // MG-424 controller / pitch-bend / pressure lane edits. Sinks that do not support them refuse (default).
    virtual Status submitExpression(const ExpressionEdit&, const EditScope&) {
        return Status::fail("pianoroll.expression_unsupported", "this editor cannot change controller lanes");
    }
};

}  // namespace mg::roll
