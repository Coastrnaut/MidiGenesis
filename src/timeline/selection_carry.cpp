// Selection carry across versions (MG-382). See include/midigenesis/timeline/selection_carry.h.
#include "midigenesis/timeline/selection_carry.h"

#include <algorithm>
#include <set>

#include "midigenesis/timeline/hierarchy.h"

namespace mg::tl {

SelectionState selectionStateOf(const SharedSelection& s) { return SelectionState{s.tracks(), s.activeTrack(), s.notes(), s.range()}; }

CarriedSelection carrySelection(const SelectionState& from, const Composition& target) {
    CarriedSelection out;
    std::set<StableId> trackIds, noteIds;
    for (const auto& t : target.tracks) {
        trackIds.insert(t.id);
        for (const auto& n : t.notes) noteIds.insert(n.id);
    }
    const std::set<StableId> tracks(from.tracks.begin(), from.tracks.end());
    for (StableId id : tracks) {
        if (trackIds.count(id)) out.kept.tracks.push_back(id);
        else ++out.droppedTracks;
    }
    if (from.active != 0) {
        if (std::binary_search(out.kept.tracks.begin(), out.kept.tracks.end(), from.active)) out.kept.active = from.active;
        else out.activeDropped = true;
    }
    const std::set<StableId> notes(from.notes.begin(), from.notes.end());
    for (StableId id : notes) {
        if (noteIds.count(id)) out.kept.notes.push_back(id);
        else ++out.droppedNotes;
    }
    if (from.range) {
        auto tl = Timeline::build(target);
        if (!tl.ok()) {
            out.rangeDropped = true;
        } else {
            auto r = remapScope(*from.range, tl.value(), target);
            if (r.ok()) out.kept.range = std::move(r).take();
            else out.rangeDropped = true;
        }
    }
    return out;
}

void applyCarried(SharedSelection& s, const CarriedSelection& c) {
    (void)s.clearTracks();
    for (StableId id : c.kept.tracks) (void)s.selectTrack(id, true);
    (void)s.setActiveTrack(c.kept.active);
    (void)s.setNotes(c.kept.notes, SelectionCause::Derived);  // MG-4079: what was newest stays newest
    if (c.kept.range) (void)s.setRange(*c.kept.range, SelectionCause::Derived);
    else (void)s.clearRange();
}

}  // namespace mg::tl
