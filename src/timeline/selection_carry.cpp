// Selection carry across versions (MG-382). See include/midigenesis/timeline/selection_carry.h.
#include "midigenesis/timeline/selection_carry.h"

namespace mg::tl {

SelectionState selectionStateOf(const SharedSelection& s) { return SelectionState{s.tracks(), s.activeTrack(), s.notes(), s.range()}; }

CarriedSelection carrySelection(const SelectionState&, const Composition&) { return {}; }  // red-phase stub

void applyCarried(SharedSelection&, const CarriedSelection&) {}  // red-phase stub

}  // namespace mg::tl
