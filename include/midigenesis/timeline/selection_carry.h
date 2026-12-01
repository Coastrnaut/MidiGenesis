#pragma once
// Selection carry across versions (MG-382). Contract: specs/382-mg-382-branch-switch/contracts/branch-switch.md.
// When the person switches the active branch (or shows another version), the shared selection (MG-434 tracks and active
// track, MG-435 range, MG-419 notes) is carried by stable identity: identities that still exist in the target song are
// kept, the others are dropped and counted. A range keeps its ticks on the surviving selected tracks (MG-435 remapScope);
// when none survives it is dropped. Deterministic for equal inputs; view state only (never stored). Part of mg_core.
#include <cstddef>
#include <optional>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/timeline/range.h"
#include "midigenesis/timeline/selection.h"

namespace mg::tl {

struct SelectionState {
    std::vector<StableId> tracks;  // sorted unique
    StableId active = 0;           // 0 = none
    std::vector<StableId> notes;   // sorted unique
    std::optional<RangeScope> range;
    bool operator==(const SelectionState&) const = default;
};

struct CarriedSelection {
    SelectionState kept;
    std::size_t droppedTracks = 0, droppedNotes = 0;
    bool activeDropped = false;
    bool rangeDropped = false;
    bool anyDropped() const { return droppedTracks > 0 || droppedNotes > 0 || activeDropped || rangeDropped; }
};

SelectionState selectionStateOf(const SharedSelection& s);
// Never fails: an unbuildable target timeline drops the range only.
CarriedSelection carrySelection(const SelectionState& from, const Composition& target);
// Replaces the selection's tracks, active track, notes and range with the carried state (listeners notified per change).
void applyCarried(SharedSelection& s, const CarriedSelection& c);

}  // namespace mg::tl
