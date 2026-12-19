// MG-1648: see motif_discovery.h.
#include "midigenesis/analysis/motif_discovery.h"

#include <algorithm>
#include <map>
#include <tuple>

#include "midigenesis/analysis/expectancy_explain.h"
#include "midigenesis/core/time.h"

namespace mg::analysis {

namespace {

using Key = std::vector<std::tuple<int, Tick, Tick>>;  // pitch, onset offset from the figure start, duration

Key figureAt(const std::vector<Note>& line, std::size_t i, std::size_t len) {
    Key k;
    for (std::size_t j = i; j < i + len; ++j) k.emplace_back(line[j].pitch, line[j].start - line[i].start, line[j].duration);
    return k;
}

bool uncounted(const std::vector<bool>& covered, std::size_t i, std::size_t len) {
    for (std::size_t j = i; j < i + len; ++j)
        if (covered[j]) return false;
    return true;
}

MotifPlace placeAt(const std::vector<Note>& line, std::size_t i, std::size_t len) {
    MotifPlace p;
    p.start = line[i].start;
    p.tagged = true;
    for (std::size_t j = i; j < i + len; ++j) {
        p.end = std::max(p.end, line[j].start + line[j].duration);
        p.noteIds.push_back(line[j].id);
        if (line[j].motifId.empty()) p.tagged = false;
    }
    return p;
}

std::vector<int> pitchesAt(const std::vector<Note>& line, std::size_t i, std::size_t len) {
    std::vector<int> p;
    for (std::size_t j = i; j < i + len; ++j) p.push_back(line[j].pitch);
    return p;
}

bool searchable(const Track& t) {
    return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != kPercussionChannel && !t.notes.empty();
}

void discoverInTrack(const Track& t, int index, MotifDiscovery& out) {
    const std::vector<Note> line = melodyLine(t);
    const std::size_t n = line.size();
    std::vector<bool> covered(n, false);
    // Ostinatos first, shortest period first: a run of the same figure, each place right after the previous one.
    for (std::size_t len = kMotifMinNotes; len <= kMotifMaxNotes; ++len) {
        std::size_t i = 0;
        while (i + len <= n) {
            if (!uncounted(covered, i, len)) { ++i; continue; }
            const Key k = figureAt(line, i, len);
            std::size_t run = 1;
            while (i + (run + 1) * len <= n && uncounted(covered, i + run * len, len) && figureAt(line, i + run * len, len) == k) ++run;
            if (run >= static_cast<std::size_t>(kOstinatoMinRun)) {
                DiscoveredOstinato o;
                o.track = index;
                o.pitches = pitchesAt(line, i, len);
                o.run = static_cast<int>(run);
                o.start = line[i].start;
                o.tagged = true;
                for (std::size_t j = i; j < i + run * len; ++j) {
                    covered[j] = true;
                    o.end = std::max(o.end, line[j].start + line[j].duration);
                    if (line[j].motifId.empty()) o.tagged = false;
                }
                out.ostinatos.push_back(o);
                i += run * len;
            } else {
                ++i;
            }
        }
    }
    // Motifs, longest first: two or more places that do not overlap and hold notes not counted yet.
    for (std::size_t len = kMotifMaxNotes; len >= static_cast<std::size_t>(kMotifMinNotes); --len) {
        if (n < len) continue;
        std::map<Key, std::vector<std::size_t>> starts;
        std::vector<Key> order;
        for (std::size_t i = 0; i + len <= n; ++i) {
            if (!uncounted(covered, i, len)) continue;
            Key k = figureAt(line, i, len);
            auto& v = starts[k];
            if (v.empty()) order.push_back(k);
            v.push_back(i);
        }
        for (const Key& k : order) {
            std::vector<std::size_t> chosen;
            for (std::size_t i : starts[k]) {
                if (!uncounted(covered, i, len)) continue;
                if (!chosen.empty() && i < chosen.back() + len) continue;
                chosen.push_back(i);
            }
            if (chosen.size() < 2) continue;
            DiscoveredMotif m;
            m.track = index;
            m.pitches = pitchesAt(line, chosen.front(), len);
            for (std::size_t i : chosen) {
                m.places.push_back(placeAt(line, i, len));
                m.tagged = m.tagged || m.places.back().tagged;
                for (std::size_t j = i; j < i + len; ++j) covered[j] = true;
            }
            out.motifs.push_back(std::move(m));
        }
    }
}

}  // namespace

Result<MotifDiscovery> discoverMotifs(const Composition& c, std::optional<int> track) {
    MotifDiscovery d;
    if (track) {
        auto ti = melodyTrack(c, track);
        if (!ti) return Result<MotifDiscovery>(ti.error());
        d.tracks.push_back(ti.value());
    } else {
        for (std::size_t i = 0; i < c.tracks.size(); ++i)
            if (searchable(c.tracks[i])) d.tracks.push_back(static_cast<int>(i));
    }
    for (int i : d.tracks) discoverInTrack(c.tracks[static_cast<std::size_t>(i)], i, d);
    auto byPlace = [](const auto& a, const auto& b) { return std::make_pair(a.track, a.start) < std::make_pair(b.track, b.start); };
    std::stable_sort(d.ostinatos.begin(), d.ostinatos.end(), byPlace);
    std::stable_sort(d.motifs.begin(), d.motifs.end(), [](const DiscoveredMotif& a, const DiscoveredMotif& b) {
        if (a.track != b.track) return a.track < b.track;
        if (a.places.front().start != b.places.front().start) return a.places.front().start < b.places.front().start;
        return a.pitches.size() > b.pitches.size();
    });
    return d;
}

Json motifDiscoveryJson(const Composition& c, const MotifDiscovery& d) {
    auto ints = [](const std::vector<int>& v) {
        Json a = Json::array();
        for (int x : v) a.push(Json(x));
        return a;
    };
    Json j = Json::object();
    j["schema"] = kMelodyMotifsSchema;
    Json fn = Json::object();
    fn["min"] = kMotifMinNotes;
    fn["max"] = kMotifMaxNotes;
    j["figure_notes"] = fn;
    j["ostinato_min_run"] = kOstinatoMinRun;
    j["tracks"] = ints(d.tracks);
    Json motifs = Json::array();
    for (const auto& m : d.motifs) {
        Json o = Json::object();
        o["track"] = m.track;
        o["notes"] = static_cast<std::uint64_t>(m.pitches.size());
        o["pitches"] = ints(m.pitches);
        o["tagged"] = m.tagged;
        Json places = Json::array();
        for (const auto& p : m.places) {
            Json q = Json::object();
            q["start"] = static_cast<std::int64_t>(p.start);
            q["position"] = formatPosition(c.timeMap.positionAt(p.start));
            q["end"] = static_cast<std::int64_t>(p.end);
            Json ids = Json::array();
            for (StableId id : p.noteIds) ids.push(Json(static_cast<std::uint64_t>(id)));
            q["note_ids"] = ids;
            q["tagged"] = p.tagged;
            places.push(q);
        }
        o["places"] = places;
        motifs.push(o);
    }
    j["motifs"] = motifs;
    Json ostinatos = Json::array();
    for (const auto& s : d.ostinatos) {
        Json o = Json::object();
        o["track"] = s.track;
        o["notes"] = static_cast<std::uint64_t>(s.pitches.size());
        o["pitches"] = ints(s.pitches);
        o["run"] = s.run;
        o["start"] = static_cast<std::int64_t>(s.start);
        o["position"] = formatPosition(c.timeMap.positionAt(s.start));
        o["end"] = static_cast<std::int64_t>(s.end);
        o["tagged"] = s.tagged;
        ostinatos.push(o);
    }
    j["ostinatos"] = ostinatos;
    j["outcome"] = d.motifs.empty() && d.ostinatos.empty() ? "none" : "found";
    j["note"] = "literal repeats only (same pitches and timing); a description of the notes, not a judgement";
    return j;
}

}  // namespace mg::analysis
