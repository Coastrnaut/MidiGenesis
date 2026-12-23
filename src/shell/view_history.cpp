// MG-2211 back and forward view history.
#include "midigenesis/shell/view_history.h"

namespace mg::shell {

void ViewHistory::visit(const ViewPlace& p, bool notesChosen) {
    if (!places_.empty() && places_[at_] == p) {
        if (notesChosen || !p.keptNotes.empty()) places_[at_].keptNotes = p.keptNotes;  // MG-4127
        return;
    }
    if (!places_.empty()) places_.erase(places_.begin() + static_cast<std::ptrdiff_t>(at_) + 1, places_.end());
    places_.push_back(p);
    if (places_.size() > kViewHistoryMax) places_.erase(places_.begin());
    at_ = places_.size() - 1;
}

std::optional<ViewPlace> ViewHistory::back(const ViewPlace& shown) {
    if (places_.empty()) return std::nullopt;
    if (!(places_[at_] == shown)) return places_[at_];
    if (at_ == 0) return std::nullopt;
    return places_[--at_];
}

std::optional<ViewPlace> ViewHistory::forward() {
    if (at_ + 1 >= places_.size()) return std::nullopt;
    return places_[++at_];
}

void ViewHistory::settle(const ViewPlace& shown) {
    if (places_.empty()) return;
    std::vector<StableId> kept = std::move(places_[at_].keptNotes);  // MG-4127
    places_[at_] = shown;
    places_[at_].keptNotes = std::move(kept);
}

void ViewHistory::clear() {
    places_.clear();
    at_ = 0;
}

}  // namespace mg::shell
