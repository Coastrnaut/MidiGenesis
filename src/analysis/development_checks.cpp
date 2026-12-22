// MG-2651: development checks report. See the header.
#include "midigenesis/analysis/development_checks.h"

#include <algorithm>
#include <cstdlib>
#include <set>

#include "midigenesis/core/random.h"

namespace mg::analysis {

namespace {

bool wholeHit(const DevelopmentOccurrence& o) { return !o.source && o.type != "fragmented"; }

int wholeHits(const Composition& song, const std::vector<Note>& motif, std::string* error) {
    auto r = detectDevelopments(song, motif);
    if (!r.ok()) {
        if (error) *error = r.error().code;
        return 0;
    }
    int n = 0;
    for (const auto& o : r.value().occurrences)
        if (wholeHit(o)) ++n;
    return n;
}

std::optional<double> ratio(int num, int den) {
    if (den <= 0) return std::nullopt;
    return static_cast<double>(num) / den;
}

Json optNum(const std::optional<double>& v) { return v ? Json(*v) : Json(); }

}  // namespace

LabelCheck checkPlantedLabel(const Composition& song, const std::vector<Note>& motif, const PlantedLabel& label) {
    LabelCheck out;
    auto r = detectDevelopments(song, motif);
    if (!r.ok()) {
        out.mismatches.push_back("missing");
        return out;
    }
    const Tick onset = song.timeMap.barToTick(label.bar - 1) + static_cast<Tick>(label.beat - 1) * song.timeMap.ppq();
    const DevelopmentOccurrence* best = nullptr;
    for (const auto& o : r.value().occurrences) {
        if (o.source || o.track != label.track || !(o.startTick <= onset && onset < o.endTick)) continue;
        if (!best || std::llabs(o.startTick - onset) < std::llabs(best->startTick - onset)) best = &o;
    }
    if (!best) {
        out.mismatches.push_back("missing");
        return out;
    }
    out.finding = *best;
    if (best->type != label.type) out.mismatches.push_back("type");
    if (best->bar != label.bar || best->beat != label.beat) out.mismatches.push_back("locator");
    if (best->semitones != label.semitones) out.mismatches.push_back("semitones");
    std::set<StableId> atSpan;
    for (const auto& t : song.tracks)
        if (t.name == label.track)
            for (const auto& n : t.notes)
                if (n.start >= best->startTick && n.start < best->endTick) atSpan.insert(n.id);
    if (std::set<StableId>(label.noteIds.begin(), label.noteIds.end()) != atSpan) out.mismatches.push_back("note_change");
    return out;
}

AlbumTrace traceAlbums(const std::vector<AlbumSong>& songs, const std::string& motifAlbum, const std::vector<Note>& motif) {
    AlbumTrace t;
    t.motifAlbum = motifAlbum;
    for (const auto& s : songs) {
        TracedSong ts{s.album, s.id, s.holdsMotif, 0, {}};
        ts.hits = wholeHits(s.song, motif, &ts.error);
        if (!s.holdsMotif) {
            const bool within = s.album == motifAlbum;
            (within ? t.unlabelledWithin : t.unlabelledAcross) += 1;
            if (ts.hits > 0) (within ? t.falseHitsWithin : t.falseHitsAcross) += 1;
        }
        t.songs.push_back(ts);
    }
    t.rateWithin = ratio(t.falseHitsWithin, t.unlabelledWithin);
    t.rateAcross = ratio(t.falseHitsAcross, t.unlabelledAcross);
    return t;
}

DetectionError detectionError(const std::vector<AlbumSong>& songs, const std::vector<Note>& motif, int patterns,
                              std::uint64_t seed) {
    DetectionError e;
    for (const auto& s : songs) {
        const int hits = wholeHits(s.song, motif, nullptr);
        if (s.holdsMotif) {
            ++e.labelled;
            if (hits == 0) ++e.misses;
        } else {
            ++e.unlabelled;
            if (hits > 0) ++e.falseHits;
        }
    }
    e.missRate = ratio(e.misses, e.labelled);
    e.falseHitRate = ratio(e.falseHits, e.unlabelled);
    e.chance.patterns = std::max(0, patterns);
    e.chance.seed = seed;
    RandomStream rng(seed);
    for (int p = 0; p < e.chance.patterns && !motif.empty(); ++p) {
        std::vector<Note> pattern = motif;
        for (std::size_t i = 1; i < pattern.size(); ++i) {
            const int step = rng.range(-kDevelopmentChanceSteps, kDevelopmentChanceSteps);
            pattern[i].pitch = std::clamp(pattern[i - 1].pitch + step, 0, 127);
        }
        for (const auto& s : songs) {
            ++e.chance.pairs;
            if (wholeHits(s.song, pattern, nullptr) > 0) ++e.chance.hits;
        }
    }
    e.chance.rate = ratio(e.chance.hits, e.chance.pairs);
    return e;
}

Result<Json> developmentChecksJson(const AlbumTrace& trace, const DetectionError& error, const Claim& claim) {
    if (claim.fixture.empty())
        return Result<Json>::fail("development.checks.scope", "a checks report names the fixture its static claim is limited to");
    Json j = Json::object();
    j["schema"] = kDevelopmentChecksSchema;
    Json c = Json::object();
    c["kind"] = "static";
    c["fixture"] = claim.fixture;
    Json ev = Json::array();
    for (const auto& t : claim.evidence) ev.push(t);
    c["evidence"] = ev;
    c["statement"] = "Holds for the named fixture and evidence only; not a general recognition rate.";
    j["claim"] = c;
    Json tr = Json::object();
    tr["motif_album"] = trace.motifAlbum;
    Json songs = Json::array();
    for (const auto& s : trace.songs) {
        Json o = Json::object();
        o["album"] = s.album;
        o["id"] = s.id;
        o["holds_motif"] = s.holdsMotif;
        o["hits"] = s.hits;
        if (!s.error.empty()) o["error"] = s.error;
        songs.push(o);
    }
    tr["songs"] = songs;
    tr["unlabelled_within"] = trace.unlabelledWithin;
    tr["unlabelled_across"] = trace.unlabelledAcross;
    tr["false_hits_within"] = trace.falseHitsWithin;
    tr["false_hits_across"] = trace.falseHitsAcross;
    tr["rate_within"] = optNum(trace.rateWithin);
    tr["rate_across"] = optNum(trace.rateAcross);
    j["trace"] = tr;
    Json er = Json::object();
    er["labelled"] = error.labelled;
    er["misses"] = error.misses;
    er["unlabelled"] = error.unlabelled;
    er["false_hits"] = error.falseHits;
    er["miss_rate"] = optNum(error.missRate);
    er["false_hit_rate"] = optNum(error.falseHitRate);
    Json ch = Json::object();
    ch["patterns"] = error.chance.patterns;
    ch["seed"] = std::to_string(error.chance.seed);
    ch["pairs"] = error.chance.pairs;
    ch["hits"] = error.chance.hits;
    ch["rate"] = optNum(error.chance.rate);
    er["chance"] = ch;
    j["error"] = er;
    return j;
}

Result<std::vector<InversionHit>> detectInversions(const Composition& song, const std::vector<Note>& motif) {
    using R = Result<std::vector<InversionHit>>;
    std::vector<Note> mirrored = motif;
    if (!mirrored.empty()) {
        const int axis = motif.front().pitch;
        for (auto& n : mirrored) {
            n.pitch = 2 * axis - n.pitch;
            if (n.pitch < 0 || n.pitch > 127)
                return R::fail("development.checks.inversion_range", "the mirrored motif leaves the MIDI pitch range");
        }
    }
    auto r = detectDevelopments(song, mirrored);
    if (!r.ok()) return r.error();
    std::vector<InversionHit> out;
    for (const auto& o : r.value().occurrences)
        if (wholeHit(o)) out.push_back({o.type, o.track, o.bar, o.beat, o.startTick, o.endTick});
    return out;
}

}  // namespace mg::analysis
