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
    bool operator==(const ViewPlace&) const = default;
};

class ViewHistory {
public:
    void visit(const ViewPlace& p);  // a new place after the current one; the same place changes nothing
    // The place to show next, or nullopt at the end. back() first returns to the current place when `shown` differs from
    // it (playback has scrolled the view away).
    std::optional<ViewPlace> back(const ViewPlace& shown);
    std::optional<ViewPlace> forward();
    void settle(const ViewPlace& shown);  // the current place as the screen really shows it after a restore
    void clear();
    std::size_t size() const { return places_.size(); }

private:
    std::vector<ViewPlace> places_;
    std::size_t at_ = 0;  // the current place; 0 when empty
};

}  // namespace mg::shell
