// MG-630 cross-track album metrics. Contract: specs/630-mg-630-cross-track-album-metrics/contracts/album-metrics.md.
// Motif recurrence by exact chromatic interval search in four forms (rhythm only labelled) and the energy, plan energy,
// tempo and density curves over the album order. Guards and descriptors, never quality scores. Qt-free, no I/O.
#include "midigenesis/composer/album_metrics.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <iterator>
#include <map>
#include <numeric>
#include <set>
#include <tuple>
#include <utility>

#include "midigenesis/analysis/album_links.h"
#include "midigenesis/analysis/similarity_representations.h"
#include "midigenesis/core/random.h"
#include "midigenesis/mgl/motif.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/theory/checkers.h"

namespace mg::album {

namespace {

Error err(const char* code, std::string message) { return Error{code, std::move(message)}; }

// Interval sequence and anchored pitch sequence of a form (anchored on the motif's first pitch).
struct FormShape {
    MotifForm form = MotifForm::Prime;
    std::vector<int> intervals;
    int firstPitch = 0;            // first pitch of the form anchored on the motif's first pitch
    std::vector<Rational> iois;    // inter-onset lengths in form order (whole notes)
};

std::vector<FormShape> formsOf(const MotifShape& s) {
    const std::size_t n = s.pitches.size();
    std::vector<Rational> iois;
    for (std::size_t i = 0; i + 1 < n; ++i) iois.push_back(s.onsets[i + 1] - s.onsets[i]);
    std::vector<Rational> rev(iois.rbegin(), iois.rend());
    const int p0 = s.pitches.front();
    std::vector<int> prime = s.pitches;
    std::vector<int> inv;
    for (int p : s.pitches) inv.push_back(2 * p0 - p);
    std::vector<int> retro(prime.rbegin(), prime.rend());
    std::vector<int> ri(inv.rbegin(), inv.rend());
    auto mk = [](MotifForm f, const std::vector<int>& pitches, std::vector<Rational> io) {
        FormShape fs;
        fs.form = f;
        fs.firstPitch = pitches.front();
        for (std::size_t i = 0; i + 1 < pitches.size(); ++i) fs.intervals.push_back(pitches[i + 1] - pitches[i]);
        fs.iois = std::move(io);
        return fs;
    };
    return {mk(MotifForm::Prime, prime, iois), mk(MotifForm::Inversion, inv, iois), mk(MotifForm::Retrograde, retro, rev),
            mk(MotifForm::RetrogradeInversion, ri, rev)};
}

// exact: hit ticks == form length x 4 x ppq; scaled: hit[i] * form[0] == hit[0] * form[i] for all i; free otherwise.
RhythmMatch rhythmOf(const std::vector<Tick>& hit, const std::vector<Rational>& form, int ppq) {
    bool exact = true, scaled = true;
    for (std::size_t i = 0; i < hit.size(); ++i) {
        const Rational want = form[i] * Rational(4LL * ppq, 1);
        if (!(want == Rational(hit[i], 1))) exact = false;
        // hit[i] / form[i] == hit[0] / form[0]  <=>  hit[i] * form0.num * formi.den == hit[0] * formi.num * form0.den
        const std::int64_t lhs = static_cast<std::int64_t>(hit[i]) * form[0].num * form[i].den;
        const std::int64_t rhs = static_cast<std::int64_t>(hit[0]) * form[i].num * form[0].den;
        if (lhs != rhs) scaled = false;
    }
    if (exact) return RhythmMatch::Exact;
    return scaled ? RhythmMatch::Scaled : RhythmMatch::Free;
}

bool isDrumTrack(const mg::Track& t) { return t.role == TrackRole::Drums || t.channel == kPercussionChannel; }

std::optional<double> opt(const std::optional<double>& v) { return v; }

}  // namespace

std::string_view motifFormName(MotifForm f) {
    switch (f) {
    case MotifForm::Prime: return "prime";
    case MotifForm::Inversion: return "inversion";
    case MotifForm::Retrograde: return "retrograde";
    case MotifForm::RetrogradeInversion: return "retrograde_inversion";
    }
    return "prime";
}

std::string_view rhythmMatchName(RhythmMatch r) {
    switch (r) {
    case RhythmMatch::Exact: return "exact";
    case RhythmMatch::Scaled: return "scaled";
    case RhythmMatch::Free: return "free";
    }
    return "free";
}

Result<MotifShape> motifShape(const Motif& m) {
    const std::string doc = "MGL 1\nCOMPOSITION \"motif\"\nTHEME " + m.name + " { " + m.mgl + " }\n";
    auto parsed = mgl::parseText(doc);
    if (!parsed.ok() || parsed.document->themes.size() != 1)
        return err("ws.album.bible", "motif " + m.name + " is not a valid MGL THEME body (MOTIF ...; RHYTHM ...)");
    const auto res = mgl::resolveMotifs(*parsed.document);
    const auto it = res.motifs.find(m.name);
    if (!res.ok() || it == res.motifs.end()) return err("ws.album.bible", "motif " + m.name + " does not resolve to notes");
    MotifShape s;
    s.name = m.name;
    Rational pos(0, 1);
    for (const auto& n : it->second.notes) {
        if (n.pitch) {
            s.pitches.push_back(*n.pitch);
            s.onsets.push_back(pos);
        }
        pos = pos + n.length;
    }
    for (std::size_t i = 0; i + 1 < s.pitches.size(); ++i) s.intervals.push_back(s.pitches[i + 1] - s.pitches[i]);
    return s;
}

std::vector<Note> motifNotes(const MotifShape& shape, int ppq) {
    const auto toTick = [ppq](const Rational& whole) { return static_cast<Tick>(whole.num * 4 * ppq / whole.den); };
    std::vector<Note> notes;
    for (std::size_t i = 0; i < shape.pitches.size(); ++i) {
        Note n;
        n.start = toTick(shape.onsets[i]);
        n.duration = i + 1 < shape.pitches.size() ? toTick(shape.onsets[i + 1]) - n.start : static_cast<Tick>(ppq);
        if (n.duration <= 0) n.duration = 1;
        n.pitch = shape.pitches[i];
        notes.push_back(n);
    }
    return notes;
}

std::vector<SearchLine> searchLines(const Composition& score) {
    std::vector<SearchLine> out;
    for (const auto& t : score.tracks) {
        if (isDrumTrack(t)) continue;
        std::map<Tick, const Note*> top;
        for (const auto& n : t.notes) {
            auto [it, inserted] = top.emplace(n.start, &n);
            if (!inserted && n.pitch > it->second->pitch) it->second = &n;
        }
        SearchLine l;
        l.track = t.name;
        for (const auto& [tick, n] : top) l.notes.push_back(n);
        out.push_back(std::move(l));
    }
    return out;
}

std::vector<MotifHit> findMotif(const MotifShape& shape, const Composition& score, std::size_t trackIndex) {
    std::vector<MotifHit> hits;
    if (!shape.searchable()) return hits;
    const auto forms = formsOf(shape);
    const std::size_t k = shape.intervals.size();
    const int ppq = score.timeMap.ppq();
    for (const auto& line : searchLines(score)) {
        const auto& ns = line.notes;
        if (ns.size() < k + 1) continue;
        for (std::size_t i = 0; i + k < ns.size(); ++i) {
            for (const auto& f : forms) {
                bool match = true;
                for (std::size_t j = 0; j < k && match; ++j) match = ns[i + j + 1]->pitch - ns[i + j]->pitch == f.intervals[j];
                if (!match) continue;
                std::vector<Tick> iois;
                for (std::size_t j = 0; j < k; ++j) iois.push_back(ns[i + j + 1]->start - ns[i + j]->start);
                MotifHit h;
                h.trackIndex = trackIndex;
                h.scoreTrack = line.track;
                h.start = ns[i]->start;
                h.form = f.form;
                h.transposition = ns[i]->pitch - f.firstPitch;
                h.rhythm = rhythmOf(iois, f.iois, ppq);
                h.tag = ns[i]->motifId;
                hits.push_back(std::move(h));
            }
        }
    }
    return hits;
}

AlbumCurve albumCurve(std::string id, std::string units, std::vector<std::optional<double>> values) {
    AlbumCurve c;
    c.id = std::move(id);
    c.units = std::move(units);
    c.values = std::move(values);
    char last = 0;
    for (std::size_t i = 0; i + 1 < c.values.size(); ++i) {
        if (!c.values[i] || !c.values[i + 1]) {
            c.differences.push_back(std::nullopt);
            c.directions += '?';
            continue;
        }
        const double d = *c.values[i + 1] - *c.values[i];
        c.differences.push_back(d);
        const char dir = std::fabs(d) <= kFlatEpsilon ? '=' : (d > 0 ? 'u' : 'd');
        c.directions += dir;
        if (dir == 'u' || dir == 'd') {
            if (last && last != dir) ++c.directionChanges;
            last = dir;
        }
    }
    for (std::size_t i = 0; i < c.values.size(); ++i) {
        if (!c.values[i]) continue;
        if (!c.peak || *c.values[i] > *c.values[*c.peak]) c.peak = i;
        if (!c.trough || *c.values[i] < *c.values[*c.trough]) c.trough = i;
    }
    if (c.peak && c.trough) c.range = *c.values[*c.peak] - *c.values[*c.trough];
    return c;
}

Result<AlbumMetrics> measureAlbum(const Album& a, const std::vector<TrackReadings>& readings, const std::vector<const Composition*>& scores) {
    if (readings.size() != a.tracks.size() || scores.size() != a.tracks.size())
        return err("ws.album.metrics", "readings and song versions must be given for every album track (" + std::to_string(a.tracks.size()) +
                                           "); got " + std::to_string(readings.size()) + " and " + std::to_string(scores.size()));
    AlbumMetrics m;
    for (const auto& t : a.tracks) m.order.push_back(t.id);

    std::size_t searchedTracks = 0;
    for (const auto* s : scores)
        if (s) ++searchedTracks;
    std::vector<bool> anyHit(a.tracks.size(), false);
    for (const auto& motif : a.bible.motifs) {
        auto shape = motifShape(motif);
        if (!shape.ok()) return shape.error();
        MotifRecurrence r;
        r.name = motif.name;
        r.notes = shape->pitches.size();
        r.status = shape->searchable() ? "searched" : "too_short";
        for (std::size_t i = 0; i < a.tracks.size(); ++i) {
            MotifTrackResult tr;
            tr.trackId = a.tracks[i].id;
            tr.searched = scores[i] != nullptr;
            if (tr.searched && shape->searchable()) {
                const auto hits = findMotif(shape.value(), *scores[i], i);
                std::set<std::string> tags;
                for (const auto& h : hits) {
                    ++tr.byForm[static_cast<std::size_t>(h.form)];
                    ++tr.byRhythm[static_cast<std::size_t>(h.rhythm)];
                    if (!h.tag.empty()) tags.insert(h.tag);
                    if (tr.examples.size() < kMaxExampleHits) tr.examples.push_back(h);
                }
                tr.hits = hits.size();
                tr.tags.assign(tags.begin(), tags.end());
            }
            if (tr.hits > 0) {
                ++r.tracksWith;
                anyHit[i] = true;
            }
            r.tracks.push_back(std::move(tr));
        }
        r.recurring = r.tracksWith >= 2;
        m.motifs.push_back(std::move(r));
    }

    std::vector<std::optional<double>> energy, plan, tempo, density;
    for (const auto& r : readings) {
        energy.push_back(r.energy);
        plan.push_back(opt(r.planEnergy));
        tempo.push_back(static_cast<double>(r.tempo));
        density.push_back(opt(r.notesPerSecond));
    }
    m.curves.push_back(albumCurve("energy", "0..1", std::move(energy)));
    m.curves.push_back(albumCurve("plan_energy", "0..1", std::move(plan)));
    m.curves.push_back(albumCurve("tempo", "BPM", std::move(tempo)));
    m.curves.push_back(albumCurve("density", "notes per second", std::move(density)));

    // Summary.
    {
        AlbumMetricValue v{"album.motif_track_coverage", std::nullopt, "guard", ""};
        const auto with = static_cast<std::size_t>(std::count(anyHit.begin(), anyHit.end(), true));
        if (searchedTracks > 0 && !a.bible.motifs.empty()) {
            v.value = static_cast<double>(with) / static_cast<double>(searchedTracks);
            v.detail = std::to_string(with) + " of " + std::to_string(searchedTracks) + " searched track(s) state a bible motif";
        } else {
            v.detail = searchedTracks == 0 ? "no track has a song version" : "the bible has no motifs";
        }
        m.summary.push_back(std::move(v));
    }
    {
        std::size_t recurring = 0;
        for (const auto& r : m.motifs)
            if (r.recurring) ++recurring;
        m.summary.push_back({"album.recurring_motifs", static_cast<double>(recurring), "descriptor",
                             std::to_string(recurring) + " of " + std::to_string(m.motifs.size()) + " bible motif(s) found in at least 2 tracks"});
    }
    for (const auto& r : m.motifs) {
        AlbumMetricValue v{"album.motif_spread." + r.name, std::nullopt, "descriptor", ""};
        if (searchedTracks > 0 && r.status == "searched") {
            v.value = static_cast<double>(r.tracksWith) / static_cast<double>(searchedTracks);
            v.detail = std::to_string(r.tracksWith) + " of " + std::to_string(searchedTracks) + " searched track(s)";
        } else {
            v.detail = r.status == "too_short" ? "motif too short to search" : "no track has a song version";
        }
        m.summary.push_back(std::move(v));
    }
    for (const auto& c : m.curves) {
        if (c.id == "plan_energy") continue;
        m.summary.push_back({"album." + c.id + "_direction_changes", static_cast<double>(c.directionChanges), "descriptor", c.directions});
    }
    {
        const AlbumCurve& t = m.curves[2];
        m.summary.push_back({"album.tempo_range", t.range, "descriptor", t.range ? "max - min planned or measured tempo" : "no tracks"});
    }
    return m;
}

MotifRule checkMotifRule(const AlbumMetrics& m) {
    MotifRule r;
    r.motifs = m.motifs.size();
    r.motifCount = r.motifs == 2 || r.motifs == 3 ? "pass" : "fail";
    bool failed = false, unmeasured = m.order.empty();
    for (std::size_t i = 0; i < m.order.size(); ++i) {
        MotifRuleTrack t{m.order[i], "not_measured", {}};
        for (const auto& motif : m.motifs) {
            if (i >= motif.tracks.size() || !motif.tracks[i].searched) continue;
            if (t.outcome == "not_measured") t.outcome = "fail";
            if (motif.tracks[i].hits == 0) continue;
            t.outcome = "pass";
            t.motifs.push_back(motif.name);
        }
        failed = failed || t.outcome == "fail";
        unmeasured = unmeasured || t.outcome == "not_measured";
        r.tracks.push_back(std::move(t));
    }
    if (r.motifs == 0) r.outcome = "not_applicable";
    else if (failed || r.motifCount == "fail") r.outcome = "fail";
    else r.outcome = unmeasured ? "not_measured" : "pass";
    return r;
}

Json motifRuleToJson(const MotifRule& r) {
    Json j = Json::object();
    j["rule"] = "states_album_motif";
    j["outcome"] = r.outcome;
    j["motifs"] = static_cast<std::int64_t>(r.motifs);
    j["motif_count"] = r.motifCount;
    Json tracks = Json::array();
    for (const auto& t : r.tracks) {
        Json x = Json::object();
        x["track"] = t.track;
        x["outcome"] = t.outcome;
        Json names = Json::array();
        for (const auto& n : t.motifs) names.push(Json(n));
        x["motifs"] = names;
        tracks.push(x);
    }
    j["tracks"] = tracks;
    j["note"] = "says whether each song states a bible motif, not how good the song is";
    return j;
}

Json albumMetricsToJson(const AlbumMetrics& m) {
    auto optJson = [](const std::optional<double>& v) { return v ? Json(*v) : Json(); };
    Json j = Json::object();
    j["schema"] = m.schema;
    j["note"] = "guards and descriptors of the album's notes and readings, not quality scores";
    Json order = Json::array();
    for (const auto& id : m.order) order.push(Json(id));
    j["order"] = order;
    Json motifs = Json::array();
    for (const auto& r : m.motifs) {
        Json x = Json::object();
        x["name"] = r.name;
        x["notes"] = static_cast<std::int64_t>(r.notes);
        x["status"] = r.status;
        x["tracks_with"] = static_cast<std::int64_t>(r.tracksWith);
        x["recurring"] = r.recurring;
        Json tracks = Json::array();
        for (const auto& t : r.tracks) {
            Json y = Json::object();
            y["track"] = t.trackId;
            y["searched"] = t.searched;
            y["hits"] = static_cast<std::int64_t>(t.hits);
            Json forms = Json::object();
            for (std::size_t f = 0; f < kMotifFormCount; ++f)
                forms[std::string(motifFormName(static_cast<MotifForm>(f)))] = static_cast<std::int64_t>(t.byForm[f]);
            y["forms"] = forms;
            Json rhythm = Json::object();
            for (std::size_t q = 0; q < kRhythmMatchCount; ++q)
                rhythm[std::string(rhythmMatchName(static_cast<RhythmMatch>(q)))] = static_cast<std::int64_t>(t.byRhythm[q]);
            y["rhythm"] = rhythm;
            Json tags = Json::array();
            for (const auto& tag : t.tags) tags.push(Json(tag));
            y["themes"] = tags;
            Json ex = Json::array();
            for (const auto& h : t.examples) {
                Json z = Json::object();
                z["song_track"] = h.scoreTrack;
                z["tick"] = static_cast<std::int64_t>(h.start);
                z["form"] = std::string(motifFormName(h.form));
                z["transposition"] = h.transposition;
                z["rhythm"] = std::string(rhythmMatchName(h.rhythm));
                z["theme"] = h.tag;
                ex.push(z);
            }
            y["examples"] = ex;
            tracks.push(y);
        }
        x["tracks"] = tracks;
        motifs.push(x);
    }
    j["motifs"] = motifs;
    Json curves = Json::array();
    for (const auto& c : m.curves) {
        Json x = Json::object();
        x["id"] = c.id;
        x["units"] = c.units;
        Json vals = Json::array();
        for (const auto& v : c.values) vals.push(optJson(v));
        x["values"] = vals;
        Json diffs = Json::array();
        for (const auto& v : c.differences) diffs.push(optJson(v));
        x["differences"] = diffs;
        x["directions"] = c.directions;
        x["peak"] = c.peak ? Json(static_cast<std::int64_t>(*c.peak)) : Json();
        x["trough"] = c.trough ? Json(static_cast<std::int64_t>(*c.trough)) : Json();
        x["range"] = optJson(c.range);
        x["direction_changes"] = static_cast<std::int64_t>(c.directionChanges);
        curves.push(x);
    }
    j["curves"] = curves;
    Json summary = Json::array();
    for (const auto& v : m.summary) {
        Json x = Json::object();
        x["id"] = v.id;
        x["value"] = optJson(v.value);
        x["kind"] = v.kind;
        x["detail"] = v.detail;
        summary.push(x);
    }
    j["summary"] = summary;
    return j;
}

const std::vector<AlbumMetricSpec>& albumMetricSpecs() {
    static const std::vector<AlbumMetricSpec> specs = {
        {"album.motif_track_coverage", "guard",
         "searched tracks with at least one hit of any bible motif (prime, inversion, retrograde or retrograde inversion at any "
         "transposition, exact semitone intervals, any rhythm) / tracks with a song version",
         "ratio 0..1", "more tracks state an album motif"},
        {"album.recurring_motifs", "descriptor", "bible motifs with hits in at least 2 tracks", "count", "more bible motifs recur across tracks"},
        {"album.motif_spread.*", "descriptor", "tracks with a hit of the motif / tracks with a song version (one value per bible motif)",
         "ratio 0..1", "the motif appears in more tracks"},
        {"album.energy_direction_changes", "descriptor",
         "sign changes between consecutive rising/falling steps of the combined-energy curve in album order (flat |d| <= 1e-9 and absent "
         "steps skipped)",
         "count", "energy alternates more often between neighbours"},
        {"album.tempo_direction_changes", "descriptor", "as album.energy_direction_changes for the tempo curve (BPM)", "count",
         "tempo alternates more often between neighbours"},
        {"album.density_direction_changes", "descriptor", "as album.energy_direction_changes for the notes-per-second curve", "count",
         "density alternates more often between neighbours"},
        {"album.tempo_range", "descriptor", "max - min of the tempo curve", "BPM", "the album spans a wider tempo range"},
    };
    return specs;
}

// ---------------- MG-695 album checks ----------------

namespace {

std::uint64_t u64(std::size_t v) { return static_cast<std::uint64_t>(v); }

std::string fmtPercent(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.2f", v);
    return buf;
}

bool pitchedPart(const mg::Track& t) {
    return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != 9;
}

std::vector<std::string> splitDash(std::string_view s) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == '-') {
            if (!cur.empty()) out.push_back(cur);
            cur.clear();
        } else if (c != ' ') {
            cur += c;
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

}  // namespace

std::vector<std::pair<std::string, Tick>> realisedRomans(const Composition& score) {
    std::vector<std::pair<std::string, Tick>> out;
    // The theory song adapter reads each chord's root and quality against the key at its onset (MGL-compiled songs
    // store chord symbols only); the stored roman is its fallback. Without a usable adapter result: stored romans.
    if (auto p = theory::voicedPassageFromComposition(score); p.ok()) {
        for (const auto& ch : p.value().chords) out.emplace_back(ch.roman, ch.tick);
        return out;
    }
    std::vector<const ChordEvent*> chords;
    for (const auto& ch : score.chords) chords.push_back(&ch);
    std::stable_sort(chords.begin(), chords.end(), [](const ChordEvent* x, const ChordEvent* y) { return x->start < y->start; });
    for (const auto* ch : chords) out.emplace_back(ch->roman, ch->start);
    return out;
}

std::string romanNumeral(std::string_view roman) {
    std::size_t i = 0;
    std::string out;
    while (i < roman.size() && (roman[i] == 'b' || roman[i] == '#')) out += roman[i++];
    const std::size_t letters = i;
    while (i < roman.size() && (roman[i] == 'I' || roman[i] == 'V' || roman[i] == 'i' || roman[i] == 'v')) out += roman[i++];
    if (i == letters) return {};  // no numeral
    if (i < roman.size() && (roman[i] == 'o' || roman[i] == '+')) out += roman[i];
    return out;
}

Result<ArcBaseline> arcBaseline(const Album& a, const std::vector<TrackReadings>& readings, const std::optional<std::string>& orderProfile,
                                std::uint64_t seed) {
    if (readings.size() != a.tracks.size()) return err("ws.album.metrics", "readings must be given for every album track");
    ArcBaseline b;
    b.seed = seed;
    const std::optional<std::string> chosen = orderProfile ? orderProfile : a.orderProfile;
    if (!chosen) return b;  // no profile chosen: no arc test
    if (!isOrderProfile(*chosen))
        return err("ws.album.order_profile", "order profile must be one of classic-v1, rise-v1, arch-v1: '" + *chosen + "'");
    b.scored = true;
    b.profile = *chosen;
    for (const auto& p : orderProfiles())
        if (p.name == b.profile) b.rule = p.rule;
    b.observedScore = orderProfileScore(b.profile, readings, a.margin).value_or(0);
    const std::size_t n = readings.size();
    auto scoreOf = [&](const std::vector<std::size_t>& perm) {
        std::vector<TrackReadings> ordered;
        ordered.reserve(n);
        for (auto i : perm) ordered.push_back(readings[i]);
        return orderProfileScore(b.profile, ordered, a.margin).value_or(0);
    };
    std::vector<std::size_t> perm(n);
    std::iota(perm.begin(), perm.end(), std::size_t{0});
    if (n <= kExhaustiveLimit) {
        b.method = "exhaustive";
        if (n > 0) do {
                const std::size_t s = scoreOf(perm);
                ++b.distribution[s];
                ++b.orders;
                if (b.orders == 1 || s < b.bestScore) {  // MG-2673: the first order reaching the best score
                    b.bestScore = s;
                    b.bestOrder = perm;
                }
            } while (std::next_permutation(perm.begin(), perm.end()));
    } else {
        b.method = "sampled";
        RandomStream rng(seed);
        for (std::size_t k = 0; k < kArcBaselineSamples; ++k) {
            std::iota(perm.begin(), perm.end(), std::size_t{0});
            rng.shuffle(perm);
            const std::size_t s = scoreOf(perm);
            ++b.distribution[s];
            ++b.orders;
            if (b.orders == 1 || s < b.bestScore) {  // MG-2673: the first sampled order reaching the best score
                b.bestScore = s;
                b.bestOrder = perm;
            }
        }
    }
    if (b.orders > 0) {
        std::size_t worse = 0, equal = 0;
        for (const auto& [score, count] : b.distribution) {
            if (score > b.observedScore) worse += count;
            if (score == b.observedScore) equal += count;
        }
        b.percentile = 100.0 * (double(worse) + double(equal) / 2.0) / double(b.orders);
        std::size_t better = 0;  // MG-1419
        for (const auto& [score, count] : b.distribution)
            if (score < b.observedScore) better += count;
        b.rank = 1 + better;
        b.ties = b.method == "exhaustive" && equal > 0 ? equal - 1 : equal;
        b.bestScore = b.distribution.begin()->first;
        b.worstScore = b.distribution.rbegin()->first;
    }
    return b;
}

// MG-1421 -----------------------------------------------------------------------------------------------------
Result<ArcDecidingPair> arcDecidingPair(const Album& a, const std::vector<TrackReadings>& readings,
                                        const std::optional<std::string>& orderProfile, std::uint64_t seed) {
    auto b = arcBaseline(a, readings, orderProfile, seed);
    if (!b.ok()) return b.error();
    ArcDecidingPair d;
    if (!b->scored || b->orders == 0) return d;
    d.scored = true;
    const std::size_t n = readings.size();
    std::vector<std::size_t> identity(n);
    std::iota(identity.begin(), identity.end(), std::size_t{0});
    if (b->observedScore <= b->bestScore) {
        d.chosen = identity;
        d.chosenScore = b->observedScore;
        d.chosenIsAlbum = true;
    } else {
        d.chosen = b->bestOrder;
        d.chosenScore = b->bestScore;
    }
    auto above = b->distribution.upper_bound(d.chosenScore);
    if (above == b->distribution.end()) return d;
    const std::size_t target = above->first;
    auto orderedOf = [&](const std::vector<std::size_t>& perm) {
        std::vector<TrackReadings> ordered;
        ordered.reserve(n);
        for (auto i : perm) ordered.push_back(readings[i]);
        return ordered;
    };
    auto scoreOf = [&](const std::vector<std::size_t>& perm) {
        return orderProfileScore(b->profile, orderedOf(perm), a.margin).value_or(0);
    };
    std::vector<std::size_t> perm = identity;
    bool got = false;
    if (n <= kExhaustiveLimit) {
        do {
            if (scoreOf(perm) == target) {
                got = true;
                break;
            }
        } while (std::next_permutation(perm.begin(), perm.end()));
    } else {
        RandomStream rng(seed);
        for (std::size_t k = 0; k < kArcBaselineSamples && !got; ++k) {
            std::iota(perm.begin(), perm.end(), std::size_t{0});
            rng.shuffle(perm);
            got = scoreOf(perm) == target;
        }
    }
    if (!got) return d;
    d.next = perm;
    d.nextScore = target;
    using Key = std::tuple<std::string, std::size_t, std::size_t>;
    auto keysOf = [&](const std::vector<std::size_t>& order) {
        std::vector<Key> keys;
        for (const auto& site : orderFailureSites(b->profile, orderedOf(order), a.margin).value_or(std::vector<OrderFailureSite>{}))
            keys.emplace_back(site.rule, order[site.from], order[site.to]);
        return keys;
    };
    const std::vector<Key> chosenKeys = keysOf(d.chosen), nextKeys = keysOf(d.next);
    for (const auto& k : nextKeys) {
        if (std::count(nextKeys.begin(), nextKeys.end(), k) > std::count(chosenKeys.begin(), chosenKeys.end(), k)) {
            d.found = true;
            d.rule = std::get<0>(k);
            d.fromPos = std::get<1>(k);
            d.toPos = std::get<2>(k);
            break;
        }
    }
    return d;
}

Json arcDecidingPairToJson(const Album& a, const ArcDecidingPair& d) {
    auto ids = [&](const std::vector<std::size_t>& order) {
        Json arr = Json::array();
        for (auto pos : order) arr.push(Json(a.tracks[pos].id));
        return arr;
    };
    Json j = Json::object();
    j["chosen_order"] = ids(d.chosen);
    j["chosen_score"] = u64(d.chosenScore);
    j["chosen_is_album"] = d.chosenIsAlbum;
    if (d.found) {
        j["next_order"] = ids(d.next);
        j["next_score"] = u64(d.nextScore);
        j["rule"] = d.rule;
        Json pair = Json::object();
        pair["from"] = a.tracks[d.fromPos].id;
        pair["to"] = a.tracks[d.toPos].id;
        j["pair"] = pair;
        j["statement"] = "the next best order (score " + std::to_string(d.nextScore) + ") fails " + d.rule + " at " +
                         a.tracks[d.fromPos].id + " -> " + a.tracks[d.toPos].id + "; the chosen order (score " +
                         std::to_string(d.chosenScore) + ") does not; advisory, the album is not re-ordered";
    } else {
        j["next_order"] = Json();
        j["next_score"] = Json();
        j["rule"] = Json();
        j["pair"] = Json();
        j["statement"] = "no other compared order scores differently (score " + std::to_string(d.chosenScore) + "); no deciding pair";
    }
    return j;
}

Json arcBaselineToJson(const ArcBaseline& b) {
    Json j = Json::object();
    if (!b.scored) {
        j["outcome"] = "no_profile";
        j["statement"] = "no profile chosen";
        j["orders"] = 0;
        return j;
    }
    j["outcome"] = "scored";
    j["profile"] = b.profile;
    j["rule"] = b.rule;
    j["observed_score"] = u64(b.observedScore);
    j["orders"] = u64(b.orders);
    j["method"] = b.method;
    j["seed"] = b.seed;
    Json dist = Json::object();
    for (const auto& [score, count] : b.distribution) dist[std::to_string(score)] = u64(count);
    j["distribution"] = dist;
    j["percentile"] = b.percentile;
    j["best_score"] = u64(b.bestScore);
    j["worst_score"] = u64(b.worstScore);
    j["statement"] = "observed order of " + b.profile + " at percentile " + fmtPercent(b.percentile) + " of " + std::to_string(b.orders) +
                     " " + b.method + " orders (lower score is better; a guard, not a quality judgement)";
    return j;
}

Result<AlbumChecks> checkAlbumConstraints(const Album& a, const std::vector<const Composition*>& scores) {
    if (scores.size() != a.tracks.size()) return err("ws.album.metrics", "scores must be given for every album track");
    AlbumChecks c;
    std::set<int> programs;
    for (const auto& p : a.bible.palette) programs.insert(p.program);
    c.programs.assign(programs.begin(), programs.end());
    c.signature = a.bible.harmonicSignature;
    std::vector<std::string> want;
    for (const auto& t : splitDash(a.bible.harmonicSignature)) want.push_back(romanNumeral(t).empty() ? t : romanNumeral(t));

    auto overall = [](const std::vector<TrackCheck>& tracks) {
        bool anyMeasured = false;
        for (const auto& t : tracks) {
            if (t.outcome == "fail") return std::string("fail");
            if (t.outcome == "pass") anyMeasured = true;
        }
        return std::string(anyMeasured ? "pass" : "not_measured");
    };

    for (std::size_t i = 0; i < a.tracks.size(); ++i) {
        const std::string& id = a.tracks[i].id;
        const Composition* score = scores[i];
        TrackCheck pal{id, "not_applicable", std::nullopt}, sig{id, "not_applicable", std::nullopt};
        if (!programs.empty()) {
            pal.outcome = score ? "pass" : "not_measured";
            if (score)
                for (const auto& t : score->tracks)
                    if (pitchedPart(t) && !programs.count(t.program)) {
                        c.violations.push_back({id, t.name, t.program});
                        pal.outcome = "fail";
                    }
        }
        if (!want.empty()) {
            sig.outcome = score ? "fail" : "not_measured";
            if (score) {
                std::vector<std::pair<std::string, Tick>> seq;  // numeral, start of its first chord
                for (const auto& [roman, start] : realisedRomans(*score)) {
                    const std::string r = romanNumeral(roman);
                    if (r.empty()) continue;
                    if (seq.empty() || seq.back().first != r) seq.emplace_back(r, start);
                }
                for (std::size_t s = 0; s + want.size() <= seq.size(); ++s) {
                    bool match = true;
                    for (std::size_t k = 0; k < want.size() && match; ++k) match = seq[s + k].first == want[k];
                    if (match) {
                        sig.outcome = "pass";
                        sig.bar = score->timeMap.tickToBar(seq[s].second).bar + 1;
                        break;
                    }
                }
            }
        }
        c.paletteTracks.push_back(pal);
        c.signatureTracks.push_back(sig);
    }
    c.paletteOutcome = programs.empty() ? "not_applicable" : overall(c.paletteTracks);
    c.signatureOutcome = want.empty() ? "not_applicable" : overall(c.signatureTracks);
    return c;
}

Json albumChecksToJson(const AlbumChecks& c) {
    Json j = Json::object();
    Json pal = Json::object();
    pal["outcome"] = c.paletteOutcome;
    Json progs = Json::array();
    for (int p : c.programs) progs.push(Json(p));
    pal["programs"] = progs;
    Json tracks = Json::array();
    for (const auto& t : c.paletteTracks) {
        Json x = Json::object();
        x["track"] = t.track;
        x["outcome"] = t.outcome;
        tracks.push(x);
    }
    pal["tracks"] = tracks;
    Json viol = Json::array();
    for (const auto& v : c.violations) {
        Json x = Json::object();
        x["track"] = v.track;
        x["part"] = v.part;
        x["program"] = v.program;
        viol.push(x);
    }
    pal["violations"] = viol;
    j["palette"] = pal;
    Json sig = Json::object();
    sig["outcome"] = c.signatureOutcome;
    sig["signature"] = c.signature;
    Json st = Json::array();
    for (const auto& t : c.signatureTracks) {
        Json x = Json::object();
        x["track"] = t.track;
        x["outcome"] = t.outcome;
        if (t.bar) x["bar"] = *t.bar;
        st.push(x);
    }
    sig["tracks"] = st;
    j["signature"] = sig;
    return j;
}

Result<DuplicationScreen> duplicationScreen(const Album& a, const std::vector<const Composition*>& scores, std::optional<double> threshold) {
    if (scores.size() != a.tracks.size()) return err("ws.album.metrics", "scores must be given for every album track");
    if (threshold && !(std::isfinite(*threshold) && *threshold > 0.0 && *threshold <= 1.0))
        return err("ws.album.dup_threshold", "the duplication threshold must be in (0, 1]");
    DuplicationScreen d;
    d.threshold = threshold.value_or(kDupThresholdDefault);
    d.thresholdStatus = threshold ? "caller_set" : "provisional";
    std::vector<std::size_t> produced;
    std::vector<analysis::ReprSet> sets(a.tracks.size());
    for (std::size_t i = 0; i < a.tracks.size(); ++i) {
        if (!scores[i]) {
            d.notMeasured.push_back(a.tracks[i].id);
            continue;
        }
        auto r = analysis::representation(*scores[i], analysis::SimRepr::Interval);
        if (!r.ok()) return r.error();
        sets[i] = std::move(r.value());
        produced.push_back(i);
    }
    bool anyFlagged = false;
    for (std::size_t x = 0; x < produced.size(); ++x)
        for (std::size_t y = x + 1; y < produced.size(); ++y) {
            const std::size_t i = produced[x], k = produced[y];
            auto cmp = analysis::compareRepresentations(sets[i], sets[k]);
            if (!cmp.ok()) return cmp.error();
            DuplicatePair p;
            p.a = a.tracks[i].id;
            p.b = a.tracks[k].id;
            p.known = cmp->known;
            if (p.known) {
                p.resemblance = cmp->resemblance;
                p.containmentAinB = cmp->containmentAinB;
                p.containmentBinA = cmp->containmentBinA;
                p.flagged = p.resemblance >= d.threshold;
            }
            anyFlagged = anyFlagged || p.flagged;
            d.pairs.push_back(std::move(p));
        }
    d.outcome = produced.size() < 2 ? "not_applicable" : anyFlagged ? "flagged" : "clear";
    return d;
}

Json duplicationScreenToJson(const DuplicationScreen& d) {
    Json j = Json::object();
    j["outcome"] = d.outcome;
    j["representation"] = analysis::simReprName(analysis::SimRepr::Interval);
    j["n"] = analysis::simReprDefaultN(analysis::SimRepr::Interval);
    j["unit"] = analysis::simReprUnit(analysis::SimRepr::Interval);
    j["version"] = analysis::kSimilarityReprVersion;
    Json t = Json::object();
    t["value"] = d.threshold;
    t["status"] = d.thresholdStatus;
    t["note"] = d.thresholdStatus == "provisional" ? "provisional, uncalibrated default; flagged pairs need a listening check"
                                                    : "set by the caller";
    j["threshold"] = t;
    Json pairs = Json::array();
    for (const auto& p : d.pairs) {
        Json x = Json::object();
        x["a"] = p.a;
        x["b"] = p.b;
        x["known"] = p.known;
        if (p.known) {
            x["resemblance"] = p.resemblance;
            x["containment_a_in_b"] = p.containmentAinB;
            x["containment_b_in_a"] = p.containmentBinA;
        }
        x["flagged"] = p.flagged;
        pairs.push(x);
    }
    j["pairs"] = pairs;
    Json nm = Json::array();
    for (const auto& s : d.notMeasured) nm.push(Json(s));
    j["not_measured"] = nm;
    return j;
}

// ---------------- MG-1417 album links ----------------

namespace {

// A bible motif as notes at `ppq`: onsets from the resolved motif, each note lasting until the next onset, the last one
// a quarter (the conversion the album analysis commands use).
analysis::AlbumMotifInput motifInput(const MotifShape& shape, int ppq) {
    analysis::AlbumMotifInput in;
    in.name = shape.name;
    const auto toTick = [ppq](const Rational& whole) { return static_cast<Tick>(whole.num * 4 * ppq / whole.den); };
    for (std::size_t i = 0; i < shape.pitches.size(); ++i) {
        Note n;
        n.start = toTick(shape.onsets[i]);
        n.duration = i + 1 < shape.pitches.size() ? toTick(shape.onsets[i + 1]) - n.start : static_cast<Tick>(ppq);
        if (n.duration <= 0) n.duration = 1;
        n.pitch = shape.pitches[i];
        in.notes.push_back(n);
    }
    return in;
}

}  // namespace

Result<AlbumLinks> albumLinks(const Album& a, const std::vector<const Composition*>& scores) {
    if (scores.size() != a.tracks.size())
        return err("ws.album.metrics", "song versions must be given for every album track (" + std::to_string(a.tracks.size()) +
                                           "); got " + std::to_string(scores.size()));
    // Resolve every declared motif first, so a bad bible refuses before anything is counted (FR-010).
    std::vector<MotifShape> shapes;
    for (const auto& motif : a.bible.motifs) {
        auto shape = motifShape(motif);
        if (!shape.ok()) return Result<AlbumLinks>(shape.error());
        shapes.push_back(std::move(shape).take());
    }
    AlbumLinks out;
    int ppq = 480;
    bool ppqSet = false;
    std::vector<analysis::AlbumSongInput> songs;
    for (std::size_t i = 0; i < a.tracks.size(); ++i) {
        songs.push_back({a.tracks[i].id, scores[i]});
        if (!scores[i]) {
            out.notMeasured.push_back(a.tracks[i].id);
        } else if (!ppqSet) {
            ppq = scores[i]->timeMap.ppq();
            ppqSet = true;
        }
    }
    std::vector<analysis::AlbumMotifInput> motifs;
    for (const auto& s : shapes) motifs.push_back(motifInput(s, ppq));

    // MG-1234 is the one link measure; one chance draw, since only its figures, count and places are read here.
    analysis::AlbumLinkOptions options;
    options.draws = 1;
    const analysis::AlbumLinkReport report = analysis::albumLinks(songs, motifs, options);

    // Declared links: searchable motifs found in two or more songs (the MG-630 recurrence rule). Counted also when MG-1234
    // measures nothing because every shared figure belongs to a declared motif (held out, counted as declared).
    for (const auto& s : shapes) {
        if (!s.searchable()) continue;
        std::size_t songsWith = 0;
        for (std::size_t i = 0; i < a.tracks.size(); ++i)
            if (scores[i] && !findMotif(s, *scores[i], i).empty()) ++songsWith;
        if (songsWith >= 2) ++out.declared;
    }

    if (!report.measured) {
        out.status = "not_applicable";
        out.reason = report.reason;
        return out;
    }
    out.status = "measured";

    out.undeclared = report.linkCount;
    out.pairsComplete = report.links.size() == report.linkCount;
    std::map<std::string, std::size_t> position;
    for (std::size_t i = 0; i < a.tracks.size(); ++i) position.emplace(a.tracks[i].id, i);
    std::set<std::pair<std::size_t, std::size_t>> pairSet;
    for (std::size_t n = 0; n < report.links.size(); ++n) {
        const auto& link = report.links[n];
        std::set<std::size_t> at;  // album positions holding this figure
        for (const auto& p : link.places)
            if (const auto it = position.find(p.song); it != position.end()) at.insert(it->second);
        for (auto x = at.begin(); x != at.end(); ++x)
            for (auto y = std::next(x); y != at.end(); ++y) pairSet.emplace(*x, *y);
        if (n < kMaxLinkFigures) {
            LinkFigure f;
            for (const auto& st : link.steps) f.steps.push_back({st.interval, st.rhythm});
            for (std::size_t i : at) f.tracks.push_back(a.tracks[i].id);
            out.figures.push_back(std::move(f));
        }
    }
    for (const auto& [x, y] : pairSet) out.pairs.emplace_back(a.tracks[x].id, a.tracks[y].id);
    return out;
}

Json albumLinksToJson(const AlbumLinks& l) {
    Json j = Json::object();
    j["status"] = l.status;
    j["reason"] = l.reason;
    j["source"] = analysis::kAlbumLinksSchema;
    j["figure_notes"] = u64(l.figureNotes);
    j["declared"] = u64(l.declared);
    j["undeclared"] = u64(l.undeclared);
    Json pairs = Json::array();
    for (const auto& [x, y] : l.pairs) {
        Json p = Json::array();
        p.push(Json(x));
        p.push(Json(y));
        pairs.push(p);
    }
    j["pairs"] = pairs;
    j["pairs_complete"] = l.pairsComplete;
    Json figures = Json::array();
    for (const auto& f : l.figures) {
        Json fj = Json::object();
        Json steps = Json::array();
        for (const auto& st : f.steps) {
            Json sj = Json::object();
            sj["interval"] = Json(static_cast<std::int64_t>(st.interval));
            sj["rhythm"] = Json(static_cast<std::int64_t>(st.rhythm));
            steps.push(sj);
        }
        fj["steps"] = steps;
        Json tr = Json::array();
        for (const auto& t : f.tracks) tr.push(Json(t));
        fj["tracks"] = tr;
        figures.push(fj);
    }
    j["figures"] = figures;
    Json nm = Json::array();
    for (const auto& s : l.notMeasured) nm.push(Json(s));
    j["not_measured"] = nm;
    j["note"] = "shared figures are measured, not judged; a link may be intended";
    return j;
}

// ---------------- MG-2667 graded timbre consistency ----------------

Result<AlbumTimbre> timbreConsistency(const Album& a, const std::vector<const Composition*>& scores) {
    if (scores.size() != a.tracks.size()) return err("ws.album.metrics", "scores must be given for every album track");
    AlbumTimbre t;
    std::set<int> programs, families;
    for (const auto& p : a.bible.palette) {
        programs.insert(p.program);
        families.insert(p.program / 8);
    }
    t.palettePrograms.assign(programs.begin(), programs.end());
    t.paletteFamilies.assign(families.begin(), families.end());
    double sumExact = 0.0, sumFamily = 0.0;
    for (std::size_t i = 0; i < a.tracks.size(); ++i) {
        TrackTimbre tt;
        tt.track = a.tracks[i].id;
        const Composition* score = scores[i];
        if (!score) {
            t.notMeasured.push_back(tt.track);
            t.tracks.push_back(tt);
            continue;
        }
        tt.measured = true;
        std::set<int> used;
        std::size_t inExact = 0, inFamily = 0;
        for (const auto& part : score->tracks) {
            if (!pitchedPart(part) || part.notes.empty()) continue;
            ++tt.parts;
            used.insert(part.program);
            if (programs.count(part.program)) ++inExact;
            if (families.count(part.program / 8)) ++inFamily;
        }
        tt.programs.assign(used.begin(), used.end());
        if (!programs.empty() && tt.parts > 0) {
            const double e = double(inExact) / double(tt.parts);
            const double f = double(inFamily) / double(tt.parts);
            tt.exact = e;
            tt.family = f;
            tt.distance = 1.0 - e;
            ++t.measured;
            sumExact += e;
            sumFamily += f;
            t.minExact = t.minExact ? std::min(*t.minExact, e) : e;
            t.maxExact = t.maxExact ? std::max(*t.maxExact, e) : e;
        }
        t.tracks.push_back(tt);
    }
    if (programs.empty()) {
        t.status = "not_applicable";
        t.reason = "the bible palette is empty";
        t.minExact.reset();
        t.maxExact.reset();
        t.measured = 0;
    } else if (t.measured == 0) {
        t.status = "not_measured";
        t.reason = "no track has a song version with a pitched part";
    } else {
        t.status = "measured";
        t.meanExact = sumExact / double(t.measured);
        t.meanFamily = sumFamily / double(t.measured);
    }
    return t;
}

namespace {
Json timbreRound6(const std::optional<double>& v) {
    if (!v) return Json();
    return Json(std::round(*v * 1e6) / 1e6);
}
Json timbreInts(const std::vector<int>& v) {
    Json a = Json::array();
    for (int x : v) a.push(Json(x));
    return a;
}
}  // namespace

Json timbreToJson(const AlbumTimbre& t) {
    Json j = Json::object();
    j["status"] = t.status;
    j["reason"] = t.reason;
    j["palette_programs"] = timbreInts(t.palettePrograms);
    j["palette_families"] = timbreInts(t.paletteFamilies);
    Json tracks = Json::array();
    for (const auto& x : t.tracks) {
        Json o = Json::object();
        o["track"] = x.track;
        o["measured"] = x.measured;
        o["parts"] = u64(x.parts);
        o["programs"] = timbreInts(x.programs);
        o["exact"] = timbreRound6(x.exact);
        o["family"] = timbreRound6(x.family);
        o["distance"] = timbreRound6(x.distance);
        tracks.push(o);
    }
    j["tracks"] = tracks;
    j["measured"] = u64(t.measured);
    j["mean_exact"] = timbreRound6(t.meanExact);
    j["mean_family"] = timbreRound6(t.meanFamily);
    j["min_exact"] = timbreRound6(t.minExact);
    j["max_exact"] = timbreRound6(t.maxExact);
    Json nm = Json::array();
    for (const auto& id : t.notMeasured) nm.push(Json(id));
    j["not_measured"] = nm;
    j["statement"] = "a descriptor of the declared palette, not a quality judgement";
    return j;
}

}  // namespace mg::album
