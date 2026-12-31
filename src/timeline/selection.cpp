// Shared selection model (MG-434). See include/midigenesis/timeline/selection.h.
#include "midigenesis/timeline/selection.h"

#include <algorithm>

namespace mg::tl {

std::size_t SharedSelection::subscribe(Listener l) {
    const std::size_t t = nextToken_++;
    listeners_[t] = std::move(l);
    return t;
}

void SharedSelection::unsubscribe(std::size_t token) { listeners_.erase(token); }

bool SharedSelection::isSelected(StableId id) const { return std::binary_search(tracks_.begin(), tracks_.end(), id); }

void SharedSelection::changed() {
    ++serial_;
    // Copy so a listener may unsubscribe itself while being notified.
    const auto ls = listeners_;
    for (const auto& [t, l] : ls)
        if (l) l(*this);
}

bool SharedSelection::selectTrack(StableId id, bool additive) {
    if (id == 0) return clearTracks();
    std::vector<StableId> next = additive ? tracks_ : std::vector<StableId>{};
    if (!std::binary_search(next.begin(), next.end(), id)) next.insert(std::upper_bound(next.begin(), next.end(), id), id);
    if (next == tracks_ && active_ == id) return false;
    tracks_ = std::move(next);
    active_ = id;
    changed();
    return true;
}

bool SharedSelection::setActiveTrack(StableId id) {
    if (id == active_) return false;
    if (id != 0 && !isSelected(id)) return false;
    active_ = id;
    changed();
    return true;
}

bool SharedSelection::clearTracks() {
    if (tracks_.empty() && active_ == 0) return false;
    tracks_.clear();
    active_ = 0;
    changed();
    return true;
}

bool SharedSelection::reconcile(const Timeline& tl) {
    std::vector<StableId> next;
    for (StableId id : tracks_)
        if (tl.lane(id)) next.push_back(id);
    const StableId act = (active_ != 0 && tl.lane(active_)) ? active_ : 0;
    if (next == tracks_ && act == active_) return false;
    tracks_ = std::move(next);
    active_ = act;
    changed();
    return true;
}

bool SharedSelection::choose(SelectionPart part, SelectionCause cause, bool setChanged) {
    const auto filled = [this](SelectionPart p) { return p == SelectionPart::Notes ? !notes_.empty() : p == SelectionPart::Range && range_.has_value(); };
    const SelectionPart was = newest_;
    if (cause == SelectionCause::Person && filled(part)) newest_ = part;
    if (!filled(newest_))
        newest_ = filled(SelectionPart::Notes) ? SelectionPart::Notes : filled(SelectionPart::Range) ? SelectionPart::Range : SelectionPart::None;
    if (!setChanged && newest_ == was) return false;
    if (cause == SelectionCause::Person && filled(part)) ++gesture_;
    changed();
    return true;
}

bool SharedSelection::setRange(RangeScope r, SelectionCause cause) {
    const bool other = !range_ || !(*range_ == r);
    if (other) range_ = std::move(r);
    return choose(SelectionPart::Range, cause, other);
}

void SharedSelection::chooseRange(RangeScope r) {
    if (setRange(std::move(r))) return;
    ++gesture_;
    changed();
}

bool SharedSelection::clearRange() {
    if (!range_) return false;
    range_.reset();
    return choose(SelectionPart::Range, SelectionCause::Derived, true);
}

bool SharedSelection::setNotes(std::vector<StableId> ids, SelectionCause cause) {
    std::sort(ids.begin(), ids.end());
    ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
    const bool other = ids != notes_;
    if (other) notes_ = std::move(ids);
    return choose(SelectionPart::Notes, cause, other);
}

bool SharedSelection::clearNotes() { return setNotes({}); }

Status syncActiveLayer(const SharedSelection& sel, roll::TrackLayerModel& layers) {
    if (layers.active() == sel.activeTrack()) return okStatus();
    return layers.setActive(sel.activeTrack());
}

}  // namespace mg::tl
