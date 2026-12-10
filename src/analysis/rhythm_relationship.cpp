// MG-1063 kick/bass accent relationship (see rhythm_relationship.h).
#include "midigenesis/analysis/rhythm_relationship.h"

#include <algorithm>
#include <cstdlib>
#include <iterator>
#include <map>
#include <set>

namespace mg::analysis {

KickBassRelationship kickBassRelationship(const Composition& c, int kickTrack, int bassTrack, Tick spanStart, Tick spanEnd) {
    KickBassRelationship r;
    const auto n = static_cast<int>(c.tracks.size());
    if (kickTrack < 0 || kickTrack >= n || bassTrack < 0 || bassTrack >= n) return r;
    std::map<Tick, int> kick;  // tick -> loudest velocity
    for (const auto& x : c.tracks[static_cast<std::size_t>(kickTrack)].notes)
        if ((x.pitch == 35 || x.pitch == 36) && x.start >= spanStart && x.start < spanEnd) {
            auto [it, fresh] = kick.emplace(x.start, x.velocity);
            if (!fresh) it->second = std::max(it->second, x.velocity);
        }
    std::map<Tick, std::vector<StableId>> bass;
    for (const auto& x : c.tracks[static_cast<std::size_t>(bassTrack)].notes)
        if (x.start >= spanStart && x.start < spanEnd) bass[x.start].push_back(x.id);
    r.kickOnsets = static_cast<int>(kick.size());
    r.bassOnsets = static_cast<int>(bass.size());
    std::set<Tick> kickSet, bassSet;
    for (const auto& [t, v] : kick) kickSet.insert(t);
    for (const auto& [t, ids] : bass) {
        bassSet.insert(t);
        if (kickSet.count(t)) ++r.shared;
        else ++r.complementary;
    }
    const auto& tm = c.timeMap;
    for (const auto& [t, v] : kick) {
        const auto pos = tm.tickToBar(t);
        const Tick beat = tm.ticksPerBeat(pos.bar);
        const bool accent = (beat > 0 && pos.tickInBar % beat == 0) || v >= 100;
        if (!accent) continue;
        ++r.kickAccents;
        if (bassSet.count(t) || bassSet.empty()) continue;
        auto it = bassSet.lower_bound(t);
        Tick best = -1;
        if (it != bassSet.end()) best = *it;
        if (it != bassSet.begin()) {
            const Tick before = *std::prev(it);
            if (best < 0 || t - before <= best - t) best = before;  // ties: the earlier onset
        }
        const Tick d = std::llabs(best - t);
        if (d < 1 || d > beat / 2 - 1) continue;
        Finding f;
        f.code = "rhythm.accent_displaced";
        f.severity = FindingSeverity::Hard;
        f.status = FindingStatus::Violated;
        f.requested = "bass onset on the kick accent at tick " + std::to_string(t);
        f.actual = "nearest bass onset at tick " + std::to_string(best);
        f.evidence = "notes";
        f.location = locateNotes(c, bassTrack, bass[best], std::min(t, best), std::max(t, best) + 1);
        f.message = "a kick accent has a bass onset " + std::to_string(d) + " tick(s) " + (best > t ? "late" : "early") + " and none on it";
        f.extra["distance_ticks"] = Json(static_cast<std::int64_t>(d));
        f.extra["kick_tick"] = Json(static_cast<std::int64_t>(t));
        r.findings.push_back(std::move(f));
    }
    r.identical = !kickSet.empty() && kickSet == bassSet;
    if (r.identical) {
        Finding f;
        f.code = "rhythm.identical_rhythm";
        f.severity = FindingSeverity::Advisory;
        f.status = FindingStatus::Violated;
        f.requested = "bass rhythm related to, not equal to, the kick rhythm";
        f.actual = "bass onsets equal the kick onsets";
        f.evidence = "notes";
        std::vector<StableId> ids;
        for (const auto& [t, v] : bass) ids.insert(ids.end(), v.begin(), v.end());
        f.location = locateNotes(c, bassTrack, ids, *bassSet.begin(), *bassSet.rbegin() + 1);
        f.message = "the bass plays exactly the kick rhythm (advice: add complementary onsets or leave space)";
        f.extra["onsets"] = Json(static_cast<std::int64_t>(bassSet.size()));
        r.findings.push_back(std::move(f));
    }
    return r;
}

}  // namespace mg::analysis
