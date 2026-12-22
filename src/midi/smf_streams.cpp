// MG-2276: event streams of two SMF files compared one by one (see the header).
#include "midigenesis/midi/smf_streams.h"

#include <algorithm>

namespace mg::midi {
namespace {

bool sameEvent(const RawEvent& a, const RawEvent& b) {
    return a.tick == b.tick && a.status == b.status && a.metaType == b.metaType && a.data == b.data;
}

std::string trackName(const RawTrack& t) {
    for (const auto& e : t.events)
        if (e.isMeta() && e.metaType == 0x03) return std::string(e.data.begin(), e.data.end());
    return {};
}

}  // namespace

std::vector<StreamChange> compareEventStreams(const SmfFile& before, const SmfFile& after) {
    std::vector<StreamChange> out;
    const std::size_t n = std::max(before.tracks.size(), after.tracks.size());
    for (std::size_t i = 0; i < n; ++i) {
        const bool inBefore = i < before.tracks.size(), inAfter = i < after.tracks.size();
        if (!inBefore) { out.push_back({static_cast<int>(i), trackName(after.tracks[i]), "added"}); continue; }
        if (!inAfter) { out.push_back({static_cast<int>(i), trackName(before.tracks[i]), "removed"}); continue; }
        const auto& x = before.tracks[i].events;
        const auto& y = after.tracks[i].events;
        if (!std::equal(x.begin(), x.end(), y.begin(), y.end(), sameEvent)) out.push_back({static_cast<int>(i), trackName(after.tracks[i]), "changed"});
    }
    return out;
}

std::vector<StreamChange> untouchedStreamChanges(const std::vector<StreamChange>& changes, const std::set<int>& touchedTracks) {
    std::vector<StreamChange> out;
    for (const auto& c : changes)
        if (!touchedTracks.count(c.track)) out.push_back(c);
    return out;
}

}  // namespace mg::midi
