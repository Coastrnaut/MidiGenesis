#pragma once
// Layered piano roll: grid divisions, snapping and quantize preview (MG-417). Qt-free, part of mg_core.
// Builds on the MG-408 integer grid: every grid position is computed directly from its index inside its bar
// (barStart + floor(k * stepNum / stepDen)), never by adding steps, so positions are exact integers and repeated
// snapping cannot drift. Divisions restart at every bar start (variable meter: each bar uses its own length; a bar
// start is always a grid position). Snapping is idempotent: snapTick(snapTick(t)) == snapTick(t).
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/core/time.h"
#include "midigenesis/pianoroll/edit.h"
#include "midigenesis/pianoroll/grid.h"
#include "midigenesis/pianoroll/viewport.h"

namespace mg::roll {

struct GridDivision {
    enum class Kind : std::uint8_t { Bar, Beat, Note };
    Kind kind = Kind::Note;
    int denominator = 16;  // Note: note value 1/denominator of a whole note; 1, 2, 4, 8, 16, 32, 64
    int tupletActual = 1;  // tuplet: `actual` notes in the time of `normal` (triplet 3:2, quintuplet 5:4); 1:1 = plain
    int tupletNormal = 1;
    bool dotted = false;   // Note only: 1.5 x the note value
    // Error pianoroll.grid_bad_division: Note denominator not a power of two in 1..64; tuplet numbers outside 1..15 or
    // only one of them 1; dotted together with a tuplet; Bar/Beat with a tuplet or dot.
    Status validate() const;
    std::string label() const;  // "Bar", "Beat", "1/16", "1/8 triplet", "1/16 5:4", "1/8 dotted"
    bool operator==(const GridDivision&) const = default;
};

GridDivision barDivision();
GridDivision beatDivision();
GridDivision noteDivision(int denominator, int actual = 1, int normal = 1);

// Exact grid step of `div` inside `bar` as a reduced rational number of ticks (num / den).
struct TickStep {
    std::int64_t num = 0;
    std::int64_t den = 1;
    bool operator==(const TickStep&) const = default;
};
TickStep gridStep(const GridDivision& div, const TimeMap& tm, int bar);

// The k-th grid position of `bar` (k >= 0): barStart + floor(k * num / den); positions at or after the next bar
// start are not part of this bar (the next bar start is that bar's position 0).
Tick gridPosition(const GridDivision& div, const TimeMap& tm, int bar, std::int64_t k);
Tick snapTick(Tick t, const GridDivision& div, const TimeMap& tm);   // nearest position; ties -> earlier; t < 0 -> 0
Tick gridFloor(Tick t, const GridDivision& div, const TimeMap& tm);  // largest position <= t (t >= 0)
Tick gridNext(Tick t, const GridDivision& div, const TimeMap& tm);   // smallest position > t

struct SnapSettings {
    bool enabled = true;
    GridDivision division{};
    bool operator==(const SnapSettings&) const = default;
};
// The override modifier inverts snapping for one gesture (snap off while held; on while held when disabled).
inline bool snapActive(const SnapSettings& s, bool overrideHeld) { return s.enabled != overrideHeld; }

// Sub-beat grid lines for drawing at `div` (bars and beats as MG-408 gridLines plus division lines), bounded: lines
// closer than minPx to the previous drawn line are omitted (reported in subOmitted).
struct DivisionLines {
    GridLines base;              // MG-408 bar/beat lines
    std::vector<std::int64_t> sub;  // x of division lines that are not bar/beat lines
    bool subOmitted = false;
};
DivisionLines divisionLines(const Viewport& vp, const TimeMap& tm, const GridDivision& div, int minPx = 4);

// Quantize preview: what quantizing the given notes would do. Nothing is changed; apply() turns it into one edit.
struct QuantizeOptions {
    GridDivision division{};
    bool starts = true;
    bool ends = false;          // also snap note ends (duration follows)
    int strengthPercent = 100;  // 1..100: move this share of the distance (rounded toward the grid)
    // MG-1560: 0 = straight; 50..75 = every second grid position of a bar lies at this share of its pair of steps.
    int swingPercent = 0;
    TickRange window{};  // MG-1560: only notes that start in it; empty = all
    bool operator==(const QuantizeOptions&) const = default;
};
struct QuantizeChange {
    StableId noteId = 0, trackId = 0;
    Tick oldStart = 0, newStart = 0, oldDuration = 0, newDuration = 0;
    bool operator==(const QuantizeChange&) const = default;
};
struct QuantizePreview {
    std::vector<QuantizeChange> changes;  // only notes that would change, ascending note ID
    std::size_t unchanged = 0;            // targets already on the grid
    std::size_t outside = 0;              // MG-1560: targets that start outside the window (not looked at)
    std::string summary() const;          // "3 notes move, 1 already on the grid[, 2 outside the time range]"
};
// Errors: pianoroll.grid_bad_division, pianoroll.quantize_bad_strength, pianoroll.quantize_bad_swing, pianoroll.note_missing.
Result<QuantizePreview> quantizePreview(const Composition& song, const std::vector<NoteTarget>& targets,
                                        const QuantizeOptions& opt);
// MG-1566: why each note of the preview changes, in its order: "C4 in bar 2: 10 ticks later, to the nearest grid line".
// Unchanged notes are only counted (summary()).
std::vector<std::string> quantizeReasons(const QuantizePreview& p, const Composition& song, const QuantizeOptions& opt);
NoteEdit quantizeEdit(const QuantizePreview& p, const std::string& scopeToken);  // EditKind::Timing

}  // namespace mg::roll
