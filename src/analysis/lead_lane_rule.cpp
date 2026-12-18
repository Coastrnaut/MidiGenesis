// MG-3704: the shared lead-lane rule mg3706-highest-median-30pct-v1; see the header.
#include "midigenesis/analysis/lead_lane_rule.h"

#include <algorithm>
#include <set>
#include <vector>

namespace mg::analysis {

namespace {

bool pitched(const Track& t) { return !t.notes.empty() && t.role != TrackRole::Drums && t.role != TrackRole::Percussion; }

// Number of bars from bar 0 to the bar of the last sounded tick of any note.
int songBars(const Composition& song) {
    bool any = false;
    Tick last = 0;
    for (const auto& t : song.tracks)
        for (const auto& n : t.notes) {
            const Tick end = n.duration > 0 ? n.start + n.duration - 1 : n.start;
            last = any ? std::max(last, end) : end;
            any = true;
        }
    if (!any) return 0;
    return song.timeMap.tickToBar(std::max<Tick>(last, 0)).bar + 1;
}

}  // namespace

double trackMedianPitch(const Track& track) {
    if (track.notes.empty()) return 0.0;
    std::vector<int> p;
    p.reserve(track.notes.size());
    for (const auto& n : track.notes) p.push_back(n.pitch);
    std::stable_sort(p.begin(), p.end());
    const std::size_t m = p.size() / 2;
    return p.size() % 2 == 1 ? static_cast<double>(p[m]) : (p[m - 1] + p[m]) / 2.0;
}

double trackBarCoverage(const Composition& song, const Track& track) {
    const int bars = songBars(song);
    if (bars <= 0) return 0.0;
    std::set<int> sounding;
    for (const auto& n : track.notes) {
        const Tick start = std::max<Tick>(n.start, 0);
        const Tick end = n.duration > 0 ? n.start + n.duration - 1 : n.start;
        const int first = song.timeMap.tickToBar(start).bar;
        const int lastBar = song.timeMap.tickToBar(std::max(end, start)).bar;
        for (int b = first; b <= lastBar && b < bars; ++b) sounding.insert(b);
    }
    return static_cast<double>(sounding.size()) / static_cast<double>(bars);
}

LeadLaneChoice leadLaneByRule(const Composition& song) {
    LeadLaneChoice best;
    for (std::size_t i = 0; i < song.tracks.size(); ++i) {
        const Track& t = song.tracks[i];
        if (!pitched(t) || trackBarCoverage(song, t) < kLeadLaneMinBarCoverage) continue;
        const double median = trackMedianPitch(t);
        if (!best.track || median > *best.medianPitch) {
            best.track = i;
            best.medianPitch = median;
        }
    }
    return best;
}

}  // namespace mg::analysis
