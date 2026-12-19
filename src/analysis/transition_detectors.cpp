// MG-1986: transition detectors. See midigenesis/analysis/transition_detectors.h and the transition design doc.
#include "midigenesis/analysis/transition_detectors.h"

#include <algorithm>
#include <map>
#include <set>

namespace mg::analysis {

namespace {

bool pitched(const Track& t) { return t.channel != 9 && t.role != TrackRole::Drums && t.role != TrackRole::Percussion; }

std::string trackName(const Track& t) { return t.name.empty() ? "track " + std::to_string(t.id) : t.name; }

struct BarCount {
    int tracks = 0, onsets = 0;
};

BarCount countBar(const Composition& c, Tick a, Tick b) {
    BarCount r;
    for (const auto& t : c.tracks) {
        bool sounding = false;
        for (const auto& n : t.notes) {
            if (n.duration <= 0) continue;
            if (n.start < b && n.start + n.duration > a) sounding = true;
            if (n.start >= a && n.start < b) ++r.onsets;
        }
        if (sounding) ++r.tracks;
    }
    return r;
}

TransitionDevice thinning(const Composition& c, int windowBar) {
    TransitionDevice d;
    d.device = "thinning";
    if (windowBar <= 0) {
        d.evaluated = false;
        d.reason = "no_window_before";
        return d;
    }
    const Tick wa = c.timeMap.barToTick(windowBar), wb = wa + c.timeMap.ticksPerBar(windowBar);
    const Tick ba = c.timeMap.barToTick(windowBar - 1);
    const BarCount w = countBar(c, wa, wb), b = countBar(c, ba, wa);
    d.tracksBefore = b.tracks;
    d.tracksWindow = w.tracks;
    d.onsetsBefore = b.onsets;
    d.onsetsWindow = w.onsets;
    d.present = w.tracks < b.tracks || w.onsets < b.onsets;
    return d;
}

TransitionDevice sweep(const Composition& c, int windowBar) {
    TransitionDevice d;
    d.device = "sweep";
    const Tick wa = c.timeMap.barToTick(windowBar), wb = wa + c.timeMap.ticksPerBar(windowBar);
    const double beat = static_cast<double>(c.timeMap.ticksPerBeat(windowBar));
    for (const auto& t : c.tracks) {
        if (!pitched(t)) continue;
        std::map<Tick, int> top;  // onset -> highest pitch
        for (const auto& n : t.notes)
            if (n.duration > 0 && n.start >= wa && n.start < wb) {
                auto [it, fresh] = top.emplace(n.start, n.pitch);
                if (!fresh) it->second = std::max(it->second, n.pitch);
            }
        const std::vector<std::pair<Tick, int>> line(top.begin(), top.end());
        std::size_t i = 0;
        while (i + 1 < line.size()) {
            const int dir = line[i + 1].second > line[i].second ? 1 : line[i + 1].second < line[i].second ? -1 : 0;
            if (dir == 0) {
                ++i;
                continue;
            }
            std::size_t j = i + 1;
            while (j + 1 < line.size() && (line[j + 1].second - line[j].second) * dir > 0) ++j;
            const int notes = static_cast<int>(j - i + 1);
            const double beats = static_cast<double>(line[j].first - line[i].first) / beat;
            if (notes >= kSweepMinNotes && beats >= 1.0 && notes > d.notes) {
                d.present = true;
                d.track = trackName(t);
                d.direction = dir > 0 ? "up" : "down";
                d.notes = notes;
                d.beats = beats;
            }
            i = j;
        }
    }
    return d;
}

bool rising(const std::vector<double>& v) {
    if (static_cast<int>(v.size()) < kRampMinBeats) return false;
    for (std::size_t i = 1; i < v.size(); ++i)
        if (v[i] < v[i - 1]) return false;
    return v.back() > v.front();
}

TransitionDevice ramp(const Composition& c, int windowBar) {
    TransitionDevice d;
    d.device = "ramp";
    const Tick wa = c.timeMap.barToTick(windowBar), wb = wa + c.timeMap.ticksPerBar(windowBar);
    const Tick pb = c.timeMap.ticksPerBeat(windowBar);
    std::vector<double> vel, cnt;
    for (Tick a = wa; a < wb; a += pb) {
        const Tick b = std::min(a + pb, wb);
        int n = 0;
        double sum = 0.0;
        for (const auto& t : c.tracks)
            for (const auto& note : t.notes)
                if (note.duration > 0 && note.start >= a && note.start < b) {
                    ++n;
                    sum += note.velocity;
                }
        if (n == 0) continue;
        vel.push_back(sum / n);
        cnt.push_back(n);
    }
    if (rising(vel)) {
        d.present = true;
        d.kind = "velocity";
        d.values = vel;
    } else if (rising(cnt)) {
        d.present = true;
        d.kind = "density";
        d.values = cnt;
    }
    return d;
}

Json deviceJson(const TransitionDevice& d) {
    JsonObject o{{"device", Json(d.device)}, {"evaluated", Json(d.evaluated)}, {"present", Json(d.present)}, {"reason", Json(d.reason)}};
    if (d.device == "thinning" && d.evaluated)
        o["evidence"] = Json(JsonObject{{"onsets_before", Json(d.onsetsBefore)},
                                        {"onsets_window", Json(d.onsetsWindow)},
                                        {"tracks_before", Json(d.tracksBefore)},
                                        {"tracks_window", Json(d.tracksWindow)}});
    if (d.device == "sweep" && d.present)
        o["evidence"] = Json(JsonObject{{"beats", Json(d.beats)}, {"direction", Json(d.direction)}, {"notes", Json(d.notes)}, {"track", Json(d.track)}});
    if (d.device == "ramp" && d.present) {
        JsonArray v;
        for (double x : d.values) v.push_back(Json(x));
        o["evidence"] = Json(JsonObject{{"kind", Json(d.kind)}, {"per_beat", Json(std::move(v))}});
    }
    return Json(std::move(o));
}

}  // namespace

TransitionReport transitions(const Composition& c) {
    TransitionReport r;
    std::vector<const Section*> secs;
    for (const auto& s : c.sections)
        if (s.bars > 0) secs.push_back(&s);
    std::stable_sort(secs.begin(), secs.end(), [](const Section* a, const Section* b) { return a->startBar < b->startBar; });
    for (std::size_t i = 1; i < secs.size(); ++i) {
        const int boundaryBar = secs[i]->startBar;
        if (boundaryBar <= 0) continue;
        BoundaryTransitions b;
        b.index = static_cast<int>(r.boundaries.size());
        b.bar = boundaryBar + 1;
        b.from = secs[i - 1]->label;
        b.to = secs[i]->label;
        const int window = boundaryBar - 1;
        b.devices = {thinning(c, window), sweep(c, window), ramp(c, window)};
        r.boundaries.push_back(std::move(b));
    }
    return r;
}

AlbumTransitionReport albumTransitions(const std::vector<std::pair<std::string, Composition>>& songs) {
    AlbumTransitionReport r;
    for (const auto& [id, song] : songs) r.tracks.push_back({id, transitions(song)});
    return r;
}

Json transitionsJson(const TransitionReport& r) {
    JsonArray arr;
    for (const auto& b : r.boundaries) {
        JsonArray devs;
        for (const auto& d : b.devices) devs.push_back(deviceJson(d));
        arr.push_back(Json(JsonObject{{"bar", Json(b.bar)}, {"devices", Json(std::move(devs))}, {"from", Json(b.from)}, {"index", Json(b.index)}, {"to", Json(b.to)}}));
    }
    return Json(JsonObject{{"boundaries", Json(std::move(arr))}, {"note", Json(kTransitionsNote)}, {"schema", Json(kTransitionsSchema)}});
}

Json albumTransitionsJson(const AlbumTransitionReport& r) {
    JsonArray arr;
    for (const auto& t : r.tracks) arr.push_back(Json(JsonObject{{"track", Json(t.trackId)}, {"transitions", transitionsJson(t.report)}}));
    return Json(JsonObject{{"note", Json(kTransitionsNote)}, {"schema", Json(kAlbumTransitionsSchema)}, {"tracks", Json(std::move(arr))}});
}

}  // namespace mg::analysis
