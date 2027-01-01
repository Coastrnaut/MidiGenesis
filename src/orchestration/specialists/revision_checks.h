#pragma once
// The note checks of the revision role (MG-217) as functions, so that a test can give them planted notes (MG-3076).
// Private to src/ and the tests: not installed, not part of the public API.
#include <algorithm>
#include <cstddef>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "midigenesis/core/owned_bars.h"
#include "midigenesis/core/score.h"

namespace mg::orch::detail {

// Jaccard distance of two note lists over (onset, pitch): 0 = the same events, 1 = none in common. Two empty lists: 0.
inline double jaccardDistance(const std::vector<Note>& a, const std::vector<Note>& b) {
    std::set<std::pair<Tick, int>> ea, eb;
    for (const auto& n : a) ea.insert({n.start, n.pitch});
    for (const auto& n : b) eb.insert({n.start, n.pitch});
    std::set<std::pair<Tick, int>> u = ea;
    u.insert(eb.begin(), eb.end());
    if (u.empty()) return 0.0;
    std::size_t inter = 0;
    for (const auto& x : ea) inter += eb.count(x);
    return 1.0 - static_cast<double>(inter) / static_cast<double>(u.size());
}

// True when two windows are less than `limit` apart. Nine equal events of ten give a hair less than 0.1 in computer arithmetic
// and count as 0.1, so the limit itself is far enough (specs/3076-mg-3076-additions-mg-217-eng/amendments/001.md).
inline bool tooClose(const std::vector<Note>& a, const std::vector<Note>& b, double limit) {
    return jaccardDistance(a, b) < limit - 1e-9;
}

// True when the two songs have the same notes everywhere except in track `track` from tick `start` up to `end` (MG-5404: an early first
// note belongs to the bar after the line, core/owned_bars.h). Songs with a different number of tracks: false.
inline bool outsideUnchanged(const Composition& before, const Composition& after, const std::string& track, Tick start, Tick end) {
    if (after.tracks.size() != before.tracks.size()) return false;
    const OwnedBars bars = ownedBars(before, start, end);
    for (std::size_t i = 0; i < before.tracks.size(); ++i) {
        std::vector<std::tuple<Tick, int, Tick, int, int>> a, b;
        auto in = [&](const std::string& name, const Note& n) { return name == track && bars.contains(n); };
        for (const auto& n : before.tracks[i].notes)
            if (!in(before.tracks[i].name, n)) a.push_back({n.start, n.pitch, n.duration, n.velocity, static_cast<int>(n.articulation)});
        for (const auto& n : after.tracks[i].notes)
            if (!in(after.tracks[i].name, n)) b.push_back({n.start, n.pitch, n.duration, n.velocity, static_cast<int>(n.articulation)});
        std::sort(a.begin(), a.end());
        std::sort(b.begin(), b.end());
        if (a != b) return false;
    }
    return true;
}

}  // namespace mg::orch::detail
