// MG-1879: album hook links. See midigenesis/analysis/album_hook_links.h.
#include "midigenesis/analysis/album_hook_links.h"

#include <algorithm>
#include <map>
#include <set>

namespace mg::analysis {

namespace {

constexpr int kUnitSteps = 4;  // six notes

int bar1(const Composition& c, Tick t) { return c.timeMap.tickToBar(t).bar + 1; }

// The top line of track `t` in [a, b): highest pitch per onset, in time order (the fingerprint's top line).
std::vector<Note> topLine(const Track& t, Tick a, Tick b) {
    std::map<Tick, Note> top;
    for (const auto& n : t.notes) {
        if (n.duration <= 0 || n.start < a || n.start >= b) continue;
        auto it = top.find(n.start);
        if (it == top.end() || n.pitch > it->second.pitch) top[n.start] = n;
    }
    std::vector<Note> out;
    for (auto& [_, n] : top) out.push_back(n);
    return out;
}

std::set<FingerprintUnit> bibleUnits(const std::vector<AlbumMotifInput>& bible) {
    std::set<FingerprintUnit> units;
    for (const auto& m : bible) {
        Composition c;
        Track t;
        t.id = 1;
        t.notes = m.notes;
        c.tracks.push_back(t);
        for (const auto& [u, _] : invariantFingerprint(c, kUnitSteps).units) units.insert(u);
    }
    return units;
}

Json placeJson(const AlbumHookLinkPlace& p, bool target) {
    JsonObject o{{"bar_first", Json(p.barFirst)}, {"bar_last", Json(p.barLast)}, {"song", Json(p.song)}, {"track", Json(p.track)}};
    if (target) o["form"] = Json(p.form);
    return Json(std::move(o));
}

}  // namespace

AlbumHookLinkReport albumHookLinks(const std::vector<AlbumSongInput>& songs, const std::vector<AlbumMotifInput>& bible,
                                   const AlbumMotifOptions& options) {
    AlbumHookLinkReport r;
    const auto held = bibleUnits(bible);
    std::vector<AlbumSongInput> measured;
    for (const auto& s : songs) {
        r.songs.push_back({s.id, s.song != nullptr, 0});
        if (s.song) measured.push_back(s);
    }
    for (std::size_t si = 0; si < songs.size(); ++si) {
        const auto& s = songs[si];
        if (!s.song) continue;
        const Composition& c = *s.song;
        struct Candidate {
            FingerprintUnit unit;
            const UnitOccurrence* first;
            int statements;
        };
        std::vector<Candidate> cands;
        const auto fp = invariantFingerprint(c, kUnitSteps);
        for (const auto& [unit, occ] : fp.units) {
            std::set<Tick> starts;
            const UnitOccurrence* first = nullptr;
            for (const auto& o : occ) {
                starts.insert(o.start);
                if (!first || o.start < first->start || (o.start == first->start && o.track < first->track)) first = &o;
            }
            if (static_cast<int>(starts.size()) >= kAlbumHookMinStatements) cands.push_back({unit, first, static_cast<int>(starts.size())});
        }
        std::sort(cands.begin(), cands.end(), [](const Candidate& a, const Candidate& b) {
            if (a.statements != b.statements) return a.statements > b.statements;
            if (a.first->start != b.first->start) return a.first->start < b.first->start;
            return a.unit < b.unit;
        });
        int searched = 0;
        for (const auto& cand : cands) {
            if (searched >= kAlbumHooksPerSong) break;
            AlbumHook h;
            h.song = s.id;
            h.figure = cand.unit;
            h.statements = cand.statements;
            const Track& tr = c.tracks[static_cast<std::size_t>(cand.first->track)];
            const auto notes = topLine(tr, cand.first->start, cand.first->end);
            for (const auto& n : notes) h.pitches.push_back(n.pitch);
            h.first = {s.id, tr.name, bar1(c, cand.first->start), bar1(c, std::max(cand.first->start, cand.first->end - 1)), ""};
            h.heldOut = held.count(cand.unit) > 0;
            if (h.heldOut) {
                ++r.heldOut;
                r.hooks.push_back(std::move(h));
                continue;
            }
            ++searched;
            const int index = static_cast<int>(r.hooks.size());
            AlbumMotifInput motif{"hook " + std::to_string(index + 1) + " of " + s.id, notes};
            r.hooks.push_back(h);
            auto map = albumMotifMap(measured, {motif}, options);
            if (!map.ok() || map.value().motifs.empty()) continue;
            for (const auto& cell : map.value().motifs[0].cells) {
                if (cell.song == s.id || cell.wholeUses == 0 || !cell.foundAboveChance) continue;
                const AlbumMotifOccurrence* use = nullptr;
                for (const auto& o : cell.occurrences)
                    if (o.type != "fragmented" && (!use || o.startTick < use->startTick)) use = &o;
                if (!use) continue;
                AlbumHookLink l;
                l.hook = index;
                l.from = h.first;
                l.to = {cell.song, use->track, use->bar, use->barLast, motifFormName(use->form)};
                l.chanceRate = cell.chanceRate;
                r.links.push_back(std::move(l));
            }
        }
        r.songs[si].hooks = searched;
    }
    return r;
}

Json albumHookLinksJson(const AlbumHookLinkReport& r) {
    JsonArray songs, hooks, links;
    for (const auto& s : r.songs) songs.push_back(Json(JsonObject{{"hooks", Json(s.hooks)}, {"measured", Json(s.measured)}, {"song", Json(s.song)}}));
    for (const auto& h : r.hooks) {
        JsonArray steps, pitches;
        for (const auto& st : h.figure) steps.push_back(Json(JsonArray{Json(st.interval), Json(st.rhythm)}));
        for (int p : h.pitches) pitches.push_back(Json(p));
        hooks.push_back(Json(JsonObject{{"first", placeJson(h.first, false)},
                                        {"held_out", Json(h.heldOut)},
                                        {"pitches", Json(std::move(pitches))},
                                        {"song", Json(h.song)},
                                        {"statements", Json(h.statements)},
                                        {"steps", Json(std::move(steps))}}));
    }
    for (const auto& l : r.links)
        links.push_back(Json(JsonObject{{"chance_rate", l.chanceRate ? Json(*l.chanceRate) : Json()},
                                        {"from", placeJson(l.from, false)},
                                        {"hook", Json(l.hook)},
                                        {"to", placeJson(l.to, true)}}));
    return Json(JsonObject{{"held_out", Json(r.heldOut)},
                           {"hooks", Json(std::move(hooks))},
                           {"links", Json(std::move(links))},
                           {"note", Json("similarity against chance, not a quality judgement and not a finding of copying")},
                           {"schema", Json(kAlbumHookLinksSchema)},
                           {"songs", Json(std::move(songs))}});
}

}  // namespace mg::analysis
