// MG-703 (R6-099): album motif map with chance baseline. See include/midigenesis/analysis/album_motif_map.h.
#include "midigenesis/analysis/album_motif_map.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "midigenesis/analysis/development_detector.h"
#include "midigenesis/analysis/motif_search.h"
#include "midigenesis/core/random.h"

namespace mg::analysis {

namespace {

bool pitchedTrack(const Track& t) {  // the MG-680 / MG-687 rule
    return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != kPercussionChannel && !t.notes.empty();
}

// The query motif shifted so that it starts one bar (4 quarters) after the song's end: the detector's "source" rule
// (an exact occurrence at the motif's own onset) can then never claim a song note.
std::vector<Note> placed(const std::vector<Note>& motif, const Composition& song) {
    std::vector<Note> out = motif;
    if (out.empty()) return out;
    const Tick at = song.endTick() + 4 * static_cast<Tick>(song.timeMap.ppq());
    const Tick first = out.front().start;
    for (auto& n : out) n.start = n.start - first + at;
    return out;
}

std::vector<Note> formOf(const std::vector<Note>& m, MotifForm f) {
    std::vector<Note> out = m;
    if (f == MotifForm::Inverted) {
        const int p0 = m.front().pitch;
        for (auto& n : out) n.pitch = std::clamp(2 * p0 - n.pitch, 0, 127);
    } else if (f == MotifForm::Retrograde) {
        out = albumMotifRetrograde(m);
    }
    return out;
}

constexpr MotifForm kForms[] = {MotifForm::Prime, MotifForm::Inverted, MotifForm::Retrograde};

std::optional<std::string> sectionAt(const Composition& c, Tick t) {
    for (const auto& s : c.sections) {
        const Tick a = c.timeMap.barToTick(s.startBar), b = c.timeMap.barToTick(s.startBar + s.bars);
        if (t >= a && t < b) return s.label.empty() ? s.type : s.label;
    }
    return std::nullopt;
}

// One single-voice view per voice line of every pitched track (what searchMotifAllVoices searches), built once per
// song for the chance draws.
struct LineView {
    int trackIndex = 0;
    Composition view;
};
std::vector<LineView> lineViews(const Composition& c) {
    std::vector<LineView> out;
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        const Track& tr = c.tracks[ti];
        if (!pitchedTrack(tr)) continue;
        for (auto& line : voiceLines(tr)) {
            LineView lv;
            lv.trackIndex = static_cast<int>(ti);
            lv.view.timeMap = c.timeMap;
            lv.view.key = c.key;
            lv.view.keyChanges = c.keyChanges;
            lv.view.sections = c.sections;
            lv.view.chords = c.chords;
            Track t;
            t.id = tr.id;
            t.name = tr.name;
            t.role = TrackRole::Lead;
            t.channel = tr.channel;
            t.notes = std::move(line.notes);
            lv.view.tracks.assign(1, std::move(t));
            out.push_back(std::move(lv));
        }
    }
    return out;
}

// Interval pool: consecutive pitch differences within every voice line, deterministic order.
std::vector<int> intervalPool(const std::vector<LineView>& lines) {
    std::vector<int> pool;
    for (const auto& lv : lines) {
        const auto& notes = lv.view.tracks.front().notes;
        for (std::size_t i = 1; i < notes.size(); ++i) pool.push_back(notes[i].pitch - notes[i - 1].pitch);
    }
    return pool;
}

// Whole uses of `query` (three forms) in the line views, deduplicated as searchMotifAllVoices does (per track: start,
// end, type, semitones) and across forms (per track: start, end).
Result<std::size_t> wholeUses(const std::vector<LineView>& lines, const std::vector<Note>& query) {
    std::set<std::tuple<int, Tick, Tick>> seen;
    std::size_t uses = 0;
    for (MotifForm f : kForms) {
        const std::vector<Note> q = formOf(query, f);
        for (const auto& lv : lines) {
            auto r = detectDevelopments(lv.view, q);
            if (!r.ok()) return Result<std::size_t>::fail(r.error().code, r.error().message);
            for (const auto& o : r->occurrences) {
                if (o.source || o.type == "fragmented") continue;
                if (!seen.insert({lv.trackIndex, o.startTick, o.endTick}).second) continue;
                ++uses;
            }
        }
    }
    return uses;
}

std::string fmtShort(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.4f", v);
    return buf;
}

}  // namespace

// MG-3466: notes that end together start together when reversed; a stable sort keeps them in the prime order (the motif
// as written), so the reversed form is the same on every platform.
std::vector<Note> albumMotifRetrograde(const std::vector<Note>& motif) {
    std::vector<Note> out = motif;
    if (out.empty()) return out;
    Tick end = 0;
    for (const auto& n : motif) end = std::max(end, n.end());
    const Tick start = motif.front().start;
    for (auto& n : out) n.start = start + (end - n.end());
    std::stable_sort(out.begin(), out.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
    return out;
}

const char* motifFormName(MotifForm f) {
    switch (f) {
        case MotifForm::Prime: return "prime";
        case MotifForm::Inverted: return "inverted";
        case MotifForm::Retrograde: return "retrograde";
    }
    return "prime";
}

std::size_t poissonBinomialUpper(const std::vector<double>& rates, double level) {
    std::vector<double> dist(rates.size() + 1, 0.0);
    dist[0] = 1.0;
    for (std::size_t i = 0; i < rates.size(); ++i) {
        const double p = std::clamp(rates[i], 0.0, 1.0);
        for (std::size_t k = i + 1; k > 0; --k) dist[k] = dist[k] * (1.0 - p) + dist[k - 1] * p;
        dist[0] *= (1.0 - p);
    }
    double cum = 0.0;
    for (std::size_t c = 0; c < dist.size(); ++c) {
        cum += dist[c];
        if (cum >= level - 1e-12) return c;
    }
    return rates.size();
}

Result<AlbumMotifMap> albumMotifMap(const std::vector<AlbumSongInput>& songs, const std::vector<AlbumMotifInput>& motifs,
                                    const AlbumMotifOptions& options) {
    AlbumMotifMap map;
    map.options = options;
    map.songs = songs;
    // Per song: line views and interval pool, built once.
    std::vector<std::vector<LineView>> views(songs.size());
    std::vector<std::vector<int>> pools(songs.size());
    for (std::size_t s = 0; s < songs.size(); ++s) {
        if (!songs[s].song) continue;
        views[s] = lineViews(*songs[s].song);
        pools[s] = intervalPool(views[s]);
    }
    for (const auto& motif : motifs) {
        AlbumMotifResult res;
        res.name = motif.name;
        res.notes = static_cast<int>(motif.notes.size());
        if (res.notes < kAlbumMotifMinNotes) {
            res.status = "not_searchable";
            res.coverage.reason = "the motif has fewer than 3 pitched notes";
            for (const auto& s : songs) {
                AlbumMotifCell cell;
                cell.song = s.id;
                cell.measured = s.song != nullptr;
                res.cells.push_back(std::move(cell));
            }
            map.motifs.push_back(std::move(res));
            continue;
        }
        res.status = "searched";
        std::vector<double> rates;
        for (std::size_t s = 0; s < songs.size(); ++s) {
            AlbumMotifCell cell;
            cell.song = songs[s].id;
            cell.measured = songs[s].song != nullptr;
            if (!cell.measured) {
                res.cells.push_back(std::move(cell));
                continue;
            }
            const Composition& song = *songs[s].song;
            const std::vector<Note> query = placed(motif.notes, song);
            // ---- observed: every voice, three forms, one detector library ----
            std::set<std::tuple<int, Tick, Tick>> seen;
            for (MotifForm f : kForms) {
                auto rep = searchMotifAllVoices(song, formOf(query, f));
                if (!rep.ok()) {
                    if (rep.error().code == "development.no_top_voice") break;  // nothing pitched: no uses
                    return Result<AlbumMotifMap>::fail(rep.error().code, rep.error().message);
                }
                for (const auto& h : rep->hits) {
                    const auto& o = h.occurrence;
                    if (o.source) continue;
                    if (!seen.insert({h.trackIndex, o.startTick, o.endTick}).second) continue;
                    AlbumMotifOccurrence occ;
                    occ.track = o.track;
                    occ.trackIndex = h.trackIndex;
                    occ.voice = h.voice;
                    occ.voiceOrder = h.voiceOrder;
                    occ.section = sectionAt(song, o.startTick);
                    occ.bar = o.bar;
                    occ.beat = o.beat;
                    occ.barLast = o.barLast;
                    occ.form = f;
                    occ.type = o.type;
                    occ.semitones = o.semitones;
                    occ.startTick = o.startTick;
                    occ.endTick = o.endTick;
                    if (o.type == "fragmented") {
                        ++cell.fragments;
                    } else {
                        ++cell.wholeUses;
                        ++cell.byForm[static_cast<std::size_t>(f)];
                        ++cell.byType[o.type];
                    }
                    cell.occurrences.push_back(std::move(occ));
                }
            }
            std::stable_sort(cell.occurrences.begin(), cell.occurrences.end(), [](const AlbumMotifOccurrence& a, const AlbumMotifOccurrence& b) {
                return std::tie(a.startTick, a.trackIndex, a.voiceOrder, a.form) < std::tie(b.startTick, b.trackIndex, b.voiceOrder, b.form);
            });
            cell.found = cell.wholeUses > 0;
            // ---- chance: interval patterns from the song's own intervals, the motif's rhythm ----
            const auto& pool = pools[s];
            if (!pool.empty() && options.chanceDraws > 0) {
                RandomStream rng = RandomStream(options.seed).substream("motif-map/" + songs[s].id + "/" + motif.name);
                std::size_t hits = 0, uses = 0;
                for (int d = 0; d < options.chanceDraws; ++d) {
                    std::vector<int> offsets(query.size(), 0);
                    for (std::size_t i = 1; i < query.size(); ++i)
                        offsets[i] = offsets[i - 1] + pool[static_cast<std::size_t>(rng.below(pool.size()))];
                    const auto [lo, hi] = std::minmax_element(offsets.begin(), offsets.end());
                    const int base = 64 - (*lo + *hi) / 2;
                    std::vector<Note> draw = query;
                    for (std::size_t i = 0; i < draw.size(); ++i) draw[i].pitch = std::clamp(base + offsets[i], 0, 127);
                    auto u = wholeUses(views[s], draw);
                    if (!u.ok()) return Result<AlbumMotifMap>::fail(u.error().code, u.error().message);
                    uses += u.value();
                    if (u.value() > 0) ++hits;
                }
                cell.chanceRate = double(hits) / double(options.chanceDraws);
                cell.chanceMean = double(uses) / double(options.chanceDraws);
                cell.foundAboveChance = cell.found && *cell.chanceRate <= options.songChance;
                rates.push_back(*cell.chanceRate);
                ++res.coverage.songsSearched;
                if (cell.found) ++res.coverage.songsWithUse;
            }
            res.cells.push_back(std::move(cell));
        }
        if (res.coverage.songsSearched == 0) {
            res.coverage.reason = "no song with a song version and an interval pool";
        } else {
            for (double r : rates) res.coverage.expectedCount += r;
            res.coverage.bandUpperCount = poissonBinomialUpper(rates, options.band);
            res.coverage.verdict = res.coverage.songsWithUse > res.coverage.bandUpperCount ? "above_chance" : "within_chance";
        }
        map.motifs.push_back(std::move(res));
    }
    return map;
}

Json albumMotifMapJson(const AlbumMotifMap& m) {
    Json j = Json::object();
    j["schema"] = kAlbumMotifMapSchema;
    j["seed"] = Json(m.options.seed);
    j["draws"] = m.options.chanceDraws;
    j["band"] = m.options.band;
    j["song_chance"] = m.options.songChance;
    j["counting"] = "whole-motif uses: every occurrence type except fragmented, in the forms prime, inverted, retrograde";
    j["interpretation"] = "measurements against chance, not quality judgements";
    Json songs = Json::array();
    for (const auto& s : m.songs) {
        Json x = Json::object();
        x["id"] = s.id;
        x["measured"] = s.song != nullptr;
        songs.push(x);
    }
    j["songs"] = songs;
    Json motifs = Json::array();
    for (const auto& r : m.motifs) {
        Json mj = Json::object();
        mj["name"] = r.name;
        mj["notes"] = r.notes;
        mj["status"] = r.status;
        Json cov = Json::object();
        if (r.status == "searched" && r.coverage.songsSearched > 0) {
            const double n = double(r.coverage.songsSearched);
            cov["songs_searched"] = Json(static_cast<std::uint64_t>(r.coverage.songsSearched));
            cov["songs_with_use"] = Json(static_cast<std::uint64_t>(r.coverage.songsWithUse));
            cov["observed"] = double(r.coverage.songsWithUse) / n;
            cov["expected_count"] = r.coverage.expectedCount;
            cov["band_upper_count"] = Json(static_cast<std::uint64_t>(r.coverage.bandUpperCount));
            cov["band_upper"] = double(r.coverage.bandUpperCount) / n;
            cov["verdict"] = r.coverage.verdict;
            cov["statement"] = std::to_string(r.coverage.songsWithUse) + " of " + std::to_string(r.coverage.songsSearched) +
                               " songs use " + r.name + "; chance expects " + fmtShort(r.coverage.expectedCount) + ", 95% band up to " +
                               std::to_string(r.coverage.bandUpperCount) + " (" + r.coverage.verdict + ")";
        } else {
            cov["verdict"] = Json();
            cov["reason"] = r.coverage.reason;
        }
        mj["coverage"] = cov;
        Json cells = Json::array();
        for (const auto& c : r.cells) {
            Json cj = Json::object();
            cj["song"] = c.song;
            cj["status"] = !c.measured ? "not_measured" : (r.status == "searched" ? "searched" : "not_searchable");
            if (c.measured && r.status == "searched") {
                cj["whole_uses"] = Json(static_cast<std::uint64_t>(c.wholeUses));
                cj["fragments"] = Json(static_cast<std::uint64_t>(c.fragments));
                Json bf = Json::object();
                for (MotifForm f : kForms) bf[motifFormName(f)] = Json(static_cast<std::uint64_t>(c.byForm[static_cast<std::size_t>(f)]));
                cj["by_form"] = bf;
                Json bt = Json::object();
                for (const auto& [t, n] : c.byType) bt[t] = Json(static_cast<std::uint64_t>(n));
                cj["by_type"] = bt;
                cj["chance_rate"] = c.chanceRate ? Json(*c.chanceRate) : Json();
                cj["chance_mean"] = c.chanceMean ? Json(*c.chanceMean) : Json();
                cj["found"] = c.found;
                cj["found_above_chance"] = c.foundAboveChance;
                Json occ = Json::array();
                for (const auto& o : c.occurrences) {
                    Json oj = Json::object();
                    oj["track"] = o.track;
                    oj["voice"] = o.voice;
                    if (o.section) oj["section"] = *o.section;
                    oj["bar"] = o.bar;
                    oj["beat"] = o.beat;
                    oj["bar_last"] = o.barLast;
                    oj["form"] = motifFormName(o.form);
                    oj["type"] = o.type;
                    oj["semitones"] = o.semitones;
                    oj["start_tick"] = static_cast<std::int64_t>(o.startTick);
                    oj["end_tick"] = static_cast<std::int64_t>(o.endTick);
                    occ.push(oj);
                }
                cj["occurrences"] = occ;
            }
            cells.push(cj);
        }
        mj["cells"] = cells;
        motifs.push(mj);
    }
    j["motifs"] = motifs;
    return j;
}

}  // namespace mg::analysis
