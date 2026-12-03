// MG-630 cross-track album metrics. Contract: specs/630-mg-630-cross-track-album-metrics/contracts/album-metrics.md.
// Motif recurrence by exact chromatic interval search in four forms (rhythm only labelled) and the energy, plan energy,
// tempo and density curves over the album order. Guards and descriptors, never quality scores. Qt-free, no I/O.
#include "midigenesis/composer/album_metrics.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <set>
#include <utility>

#include "midigenesis/mgl/motif.h"
#include "midigenesis/mgl/parser.h"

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

}  // namespace mg::album
