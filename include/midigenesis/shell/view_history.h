#pragma once
// MG-2211 back and forward view history of the piano roll (Alt+Left, Alt+Right). Contract:
// specs/2211-mg-2211-rs-007-residual-same-gap-as-r-b-0020-s-view-history-residual/contracts/view-history.md.
// Up to 50 places the person rested on, in order, and the current one. View state only: never stored, never part of the
// song. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "midigenesis/core/score.h"

namespace mg::shell {

inline constexpr std::size_t kViewHistoryMax = 50;

struct ViewPlace {
    StableId activeTrack = 0;  // 0 = none
    std::int64_t zoomNum = 1, zoomDen = 4;
    int rowHeight = 8;
    std::int64_t scrollX = 0, scrollY = 0;
    // MG-4127: the notes selected when a finding was opened from this place; empty for places the person rested on.
    // Not part of the place's identity: two places that differ only here are the same place.
    std::vector<StableId> keptNotes;
    bool operator==(const ViewPlace& o) const {
        return activeTrack == o.activeTrack && zoomNum == o.zoomNum && zoomDen == o.zoomDen && rowHeight == o.rowHeight &&
               scrollX == o.scrollX && scrollY == o.scrollY;
    }
};

class ViewHistory {
public:
    // A new place after the current one. The same place takes p's keptNotes when there are any, and always when
    // `notesChosen` (a finding opened from here: what is selected now, even nothing, replaces the earlier notes).
    void visit(const ViewPlace& p, bool notesChosen = false);
    // The place to show next, or nullopt at the end. back() first returns to the current place when `shown` differs from
    // it (playback has scrolled the view away).
    std::optional<ViewPlace> back(const ViewPlace& shown);
    std::optional<ViewPlace> forward();
    void settle(const ViewPlace& shown);  // the current place as the screen really shows it after a restore (keptNotes kept)
    // MG-4127: the notes remembered with the current place. A step to it selected them, so they are no new choice.
    std::vector<StableId> keptHere() const { return places_.empty() ? std::vector<StableId>{} : places_[at_].keptNotes; }
    void clear();
    std::size_t size() const { return places_.size(); }

private:
    std::vector<ViewPlace> places_;
    std::size_t at_ = 0;  // the current place; 0 when empty
};

}  // namespace mg::shell
