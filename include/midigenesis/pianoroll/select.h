#pragma once
// Layered piano roll: selection tools (MG-419). Qt-free, part of mg_core.
// Lasso (rectangle) and time-range selection, Shift (add) / Ctrl (toggle) modes, a keyboard note cursor, selection
// by stable note IDs and a selection summary. Every tool selects only editable (unlocked) notes of the edit scope's
// tracks; selections are view state (never written to the song or its undo history).
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/pianoroll/edit.h"
#include "midigenesis/pianoroll/scene.h"
#include "midigenesis/pianoroll/viewport.h"

namespace mg::roll {

// MG-1503: whether a pitch has a row in the view. `rows` as in Viewport: empty = all pitches are shown. Every tool below that
// gets `rows` leaves out notes without one, so nobody changes notes that the folded drum view hides.
bool pitchShown(const std::vector<int>& rows, int pitch);

enum class SelectMode : std::uint8_t { Replace, Add, Toggle };

// Notes whose noteRect intersects `r` (viewport-relative, half-open), via the scene's interval index. Ascending ID.
std::vector<NoteTarget> notesInRect(const Scene& scene, const EditScope& scope, const Viewport& vp, const PixelRect& r);
// Notes whose start lies in [r.begin, r.end) (any pitch). Ascending ID.
std::vector<NoteTarget> notesStartingIn(const Scene& scene, const EditScope& scope, TickRange r, const std::vector<int>& rows = {});
// Replace: picked; Add: union; Toggle: symmetric difference. Inputs and output ascending by note ID.
std::vector<NoteTarget> combineSelection(const std::vector<NoteTarget>& current, const std::vector<NoteTarget>& picked,
                                         SelectMode mode);

// The scope's editable notes in the order (start, pitch, ID).
std::vector<NoteTarget> scopeOrder(const Scene& scene, const EditScope& scope, const std::vector<int>& rows = {});
// Keyboard note cursor: the same order with the locked notes of the scope's tracks (MG-1564). They can be read there, not
// changed: a stop on one selects nothing.
std::vector<NoteTarget> cursorOrder(const Scene& scene, const EditScope& scope, const std::vector<int>& rows = {});
enum class CursorStep : std::uint8_t { Next, Prev, Up, Down };
// Next/Prev: neighbour in cursor order (none at the ends: the cursor stays). Up/Down: among notes sounding at the
// cursor note's start tick, the next higher/lower pitch; otherwise the note with the nearest start among higher/lower
// pitches (ties: earlier start, then lower ID). Without a valid cursor: the first (Next/Up/Down) or last (Prev) note.
// Returns 0 when the scope has no notes.
StableId stepCursor(const Scene& scene, const EditScope& scope, StableId cursor, CursorStep step, const std::vector<int>& rows = {});

struct IdRejection {
    StableId id = 0;
    std::string reason;  // missing | out_of_scope | locked | hidden_row
    bool operator==(const IdRejection&) const = default;
};
struct IdSelection {
    std::vector<NoteTarget> selected;  // ascending, unique
    std::vector<IdRejection> rejected; // in input order, unique
};
IdSelection resolveIds(const Scene& scene, const EditScope& scope, const std::vector<StableId>& ids, const std::vector<int>& rows = {});

inline constexpr std::size_t kSummaryMaxIds = 8;
struct SelectionSummary {
    std::size_t notes = 0;
    std::size_t tracks = 0;
    std::string text;  // "No notes selected" / "1 note selected in 1 track: 12" / "9 notes selected in 2 tracks"
};
SelectionSummary selectionSummary(const std::vector<NoteTarget>& selection);

// MG-1575: earlier selections, to go back one by one. View state: never in the song or its undo list.
class SelectionHistory {
public:
    static constexpr std::size_t kCapacity = 50;
    void record(const std::vector<NoteTarget>& now);  // after a finished gesture or command; nothing when it is unchanged
    // The last earlier selection of which something is left and that differs from the present one. Notes that are gone,
    // locked, outside the scope or without a row are left out. Empty when there is none.
    std::optional<std::vector<NoteTarget>> back(const Scene& scene, const EditScope& scope, const std::vector<int>& rows = {});
    void clear();

private:
    std::vector<NoteTarget> now_;
    std::vector<std::vector<NoteTarget>> past_;  // newest last
};

}  // namespace mg::roll
