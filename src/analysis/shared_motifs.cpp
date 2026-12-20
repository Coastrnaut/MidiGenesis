// MG-2045: shared motifs (contract specs/2045-mg-2045-evaluation-melody-and-motif-system-guard/contracts/shared-motifs.md).
#include "midigenesis/analysis/shared_motifs.h"

#include <algorithm>
#include <map>
#include <tuple>

namespace mg::analysis {

namespace {

bool pitchedPart(const Track& t) { return t.role != TrackRole::Drums && t.role != TrackRole::Percussion; }

// The part's melody line: the highest note per onset among notes of positive duration, onset order.
std::vector<const Note*> lineOf(const Track& t) {
    std::map<Tick, const Note*> top;
    for (const auto& n : t.notes) {
        if (n.duration <= 0) continue;
        auto it = top.find(n.start);
        if (it == top.end() || n.pitch > it->second->pitch) top[n.start] = &n;
    }
    std::vector<const Note*> v;
    v.reserve(top.size());
    for (auto& [tick, n] : top) v.push_back(n);
    return v;
}

using Key = std::tuple<std::vector<Tick>, std::vector<Tick>, std::vector<int>>;

}  // namespace

SharedMotifs findSharedMotifs(const Composition& c, SharedMotifOptions options) {
    // key -> track -> first place (start, first pitch, intervals of that place)
    std::map<Key, std::map<int, std::pair<SharedMotifPlace, std::vector<int>>>> seen;
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        const Track& t = c.tracks[ti];
        if (!pitchedPart(t)) continue;
        const auto line = lineOf(t);
        for (std::size_t i = 0; i + 4 <= line.size(); ++i) {
            std::vector<Tick> off, dur;
            std::vector<int> iv;
            for (std::size_t k = 0; k < 4; ++k) {
                off.push_back(line[i + k]->start - line[i]->start);
                dur.push_back(line[i + k]->duration);
                if (k > 0) iv.push_back(line[i + k]->pitch - line[i + k - 1]->pitch);
            }
            Key key{off, dur, options.requirePitchMatch ? iv : std::vector<int>{}};
            auto& byTrack = seen[key];
            if (byTrack.count(int(ti))) continue;  // keep the part's first place
            SharedMotifPlace p;
            p.track = int(ti);
            p.start = line[i]->start;
            p.firstPitch = line[i]->pitch;
            byTrack.emplace(int(ti), std::make_pair(p, iv));
        }
    }
    std::vector<SharedMotif> all;
    for (auto& [key, byTrack] : seen) {
        if (byTrack.size() < 2) continue;
        SharedMotif m;
        m.offsets = std::get<0>(key);
        m.durations = std::get<1>(key);
        m.intervals = byTrack.begin()->second.second;
        const int first = byTrack.begin()->second.first.firstPitch;
        for (auto& [track, place] : byTrack) {
            SharedMotifPlace p = place.first;
            p.transposition = p.firstPitch - first;
            m.parts.push_back(p);
        }
        all.push_back(std::move(m));
    }
    const auto earliest = [](const SharedMotif& m) {
        Tick s = m.parts.front().start;
        for (const auto& p : m.parts) s = std::min(s, p.start);
        return s;
    };
    std::stable_sort(all.begin(), all.end(), [&](const SharedMotif& a, const SharedMotif& b) {
        return std::make_tuple(earliest(a), std::cref(a.offsets), std::cref(a.durations), std::cref(a.intervals)) <
               std::make_tuple(earliest(b), std::cref(b.offsets), std::cref(b.durations), std::cref(b.intervals));
    });
    SharedMotifs out;
    out.truncated = all.size() > kMaxSharedMotifs;
    if (out.truncated) all.resize(kMaxSharedMotifs);
    out.entries = std::move(all);
    return out;
}

Json sharedMotifsJson(const SharedMotifs& s) {
    JsonArray arr;
    for (const auto& m : s.entries) {
        Json e = Json::object();
        JsonArray off, dur, iv, parts;
        for (Tick x : m.offsets) off.emplace_back(static_cast<std::int64_t>(x));
        for (Tick x : m.durations) dur.emplace_back(static_cast<std::int64_t>(x));
        for (int x : m.intervals) iv.emplace_back(x);
        for (const auto& p : m.parts) {
            Json q = Json::object();
            q["track"] = Json(p.track);
            q["start"] = Json(static_cast<std::int64_t>(p.start));
            q["first_pitch"] = Json(p.firstPitch);
            q["transposition"] = Json(p.transposition);
            parts.push_back(std::move(q));
        }
        e["offsets"] = Json(std::move(off));
        e["durations"] = Json(std::move(dur));
        e["intervals"] = Json(std::move(iv));
        e["parts"] = Json(std::move(parts));
        arr.push_back(std::move(e));
    }
    return Json(std::move(arr));
}

}  // namespace mg::analysis
