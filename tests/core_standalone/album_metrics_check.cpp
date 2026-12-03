// MG-630 cross-track album metrics check: links only mg_core and runs in every preset including the core-only one.
// Motif shapes; the four-form interval search on a synthetic score with hand-counted hits (transposition, rhythm
// labels, MG-615 tags, top-note reduction, drum exclusion, a line without the motif); the fixture EP oracle (BEACON
// and TIDE recurring across tracks, transposed, inverted and augmented); curves against hand-computed values; edge
// cases (too-short motif, no song version, empty album, size mismatch); JSON and the album metric list.
// Usage: album_metrics_check <tests/fixtures/album> ; prints "album_metrics_check: OK" on success.
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/composer/album.h"
#include "midigenesis/composer/album_metrics.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

namespace fs = std::filesystem;
using namespace mg;
using namespace mg::album;

namespace {

fs::path gFixtures;

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

bool near(double a, double b, double eps = 1e-6) { return std::fabs(a - b) <= eps; }
bool nearOpt(const std::optional<double>& a, double b, double eps = 1e-6) { return a.has_value() && near(*a, b, eps); }

Result<Album> fixtureAlbum() {
    auto j = Json::parse(readFile(gFixtures / "album.json"));
    if (!j.ok()) return j.error();
    return albumFromJson(j.value());
}

// One track of the synthetic score. pitches/onsets in ticks (480 ppq); `under` adds a lower note at every onset.
mg::Track lineTrack(Composition& c, const std::string& name, TrackRole role, int channel, const std::vector<int>& pitches,
                    const std::vector<Tick>& onsets, bool under = false, const std::string& firstTag = "") {
    mg::Track t;
    t.id = c.allocateId();
    t.name = name;
    t.role = role;
    t.channel = channel;
    for (std::size_t i = 0; i < pitches.size(); ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = onsets[i];
        n.duration = 240;
        n.pitch = pitches[i];
        if (i == 0) n.motifId = firstTag;
        t.notes.push_back(n);
        if (under) {
            Note low = n;
            low.id = c.allocateId();
            low.pitch = pitches[i] - 24;
            low.motifId.clear();
            t.notes.push_back(low);
        }
    }
    return t;
}

std::vector<MotifHit> hitsIn(const std::vector<MotifHit>& all, const std::string& track) {
    std::vector<MotifHit> v;
    for (const auto& h : all)
        if (h.scoreTrack == track) v.push_back(h);
    return v;
}

// ---------------- shapes and search ----------------

int checkShapes() {
    auto a = fixtureAlbum();
    CHECK(a.ok());
    auto beacon = motifShape(a->bible.motifs[0]);
    CHECK_MSG(beacon.ok(), beacon.ok() ? "" : beacon.error().message);
    // A4 D5 E5 F#5 E5 E5 C#5 B4 A4
    CHECK((beacon->pitches == std::vector<int>{69, 74, 76, 78, 76, 76, 73, 71, 69}));
    CHECK((beacon->intervals == std::vector<int>{5, 2, 2, -2, 0, -3, -2, -2}));
    // RHYTHM 1/4 1/8 1/8 1/4. 1/8 1/4 1/8 1/8 1/2 -> onsets 0, 1/4, 3/8, 1/2, 7/8, 1, 5/4, 11/8, 3/2
    CHECK(beacon->onsets.size() == 9 && beacon->onsets[3] == Rational(1, 2) && beacon->onsets[4] == Rational(7, 8));
    CHECK(beacon->searchable());
    // Rests are removed from pitches but lengthen the gap.
    auto rest = motifShape({"REST", "MOTIF C4 R D4 E4; RHYTHM 1/4 1/4 1/4 1/4"});
    CHECK(rest.ok() && (rest->pitches == std::vector<int>{60, 62, 64}) && rest->onsets[1] == Rational(1, 2));
    auto two = motifShape({"TWO", "MOTIF C4 D4; RHYTHM 1/4 1/4"});
    CHECK(two.ok() && !two->searchable());
    auto bad = motifShape({"BAD", "MOTIF Q9; RHYTHM 1/4"});
    CHECK(!bad.ok() && bad.error().code == "ws.album.bible");
    CHECK(motifFormName(MotifForm::RetrogradeInversion) == "retrograde_inversion" && motifFormName(MotifForm::Prime) == "prime");
    CHECK(rhythmMatchName(RhythmMatch::Scaled) == "scaled" && rhythmMatchName(RhythmMatch::Free) == "free");
    return 0;
}

int checkSearch() {
    // Motif C4 D4 E4 C4 in quarters: intervals +2 +2 -4.
    auto shape = motifShape({"M", "MOTIF C4 D4 E4 C4; RHYTHM 1/4 1/4 1/4 1/4"});
    CHECK(shape.ok() && (shape->intervals == std::vector<int>{2, 2, -4}));
    Composition c;  // 480 ppq
    // P: prime up 7 (G4 A4 B4 G4), exact quarters.
    c.tracks.push_back(lineTrack(c, "P", TrackRole::Lead, 0, {67, 69, 71, 67}, {0, 480, 960, 1440}));
    // I: inversion (form C4 Bb3 Ab3 C4) up 16 (E5 D5 C5 E5), half notes: scaled.
    c.tracks.push_back(lineTrack(c, "I", TrackRole::Lead, 1, {76, 74, 72, 76}, {0, 960, 1920, 2880}));
    // R: retrograde (form C4 E4 D4 C4) up 2 (D4 F#4 E4 D4), uneven gaps: free; chord notes below every onset.
    c.tracks.push_back(lineTrack(c, "R", TrackRole::Pad, 2, {62, 66, 64, 62}, {0, 240, 960, 1200}, true));
    // Q: retrograde inversion (form C4 Ab3 Bb3 C4) up 9 (A4 F4 G4 A4), exact; first note tagged by MG-615.
    c.tracks.push_back(lineTrack(c, "Q", TrackRole::Lead, 3, {69, 65, 67, 69}, {0, 480, 960, 1440}, false, "HOOK"));
    // D: the motif itself on a drum track: never searched.
    c.tracks.push_back(lineTrack(c, "D", TrackRole::Drums, kPercussionChannel, {60, 62, 64, 60}, {0, 480, 960, 1440}));
    // C: the motif on channel 10 with another role: never searched.
    c.tracks.push_back(lineTrack(c, "C", TrackRole::Percussion, kPercussionChannel, {60, 62, 64, 60}, {0, 480, 960, 1440}));
    // N: no motif.
    c.tracks.push_back(lineTrack(c, "N", TrackRole::Bass, 4, {48, 48, 48, 48, 48}, {0, 480, 960, 1440, 1920}));
    // L: prime stated twice in a row (looping theme): 2 hits.
    c.tracks.push_back(lineTrack(c, "L", TrackRole::Lead, 5, {60, 62, 64, 60, 60, 62, 64, 60}, {0, 480, 960, 1440, 1920, 2400, 2880, 3360}));

    const auto lines = searchLines(c);
    CHECK(lines.size() == 6);  // D and C excluded
    for (const auto& l : lines) CHECK(l.track != "D" && l.track != "C");
    const SearchLine* r = nullptr;
    for (const auto& l : lines)
        if (l.track == "R") r = &l;
    CHECK(r && r->notes.size() == 4 && r->notes[1]->pitch == 66);  // top note per onset

    const auto hits = findMotif(shape.value(), c, 7);
    CHECK(hits.size() == 6);  // P, I, R, Q once each and L twice
    auto p = hitsIn(hits, "P");
    CHECK(p.size() == 1 && p[0].form == MotifForm::Prime && p[0].transposition == 7 && p[0].rhythm == RhythmMatch::Exact &&
          p[0].start == 0 && p[0].trackIndex == 7 && p[0].tag.empty());
    auto i = hitsIn(hits, "I");
    CHECK(i.size() == 1 && i[0].form == MotifForm::Inversion && i[0].transposition == 16 && i[0].rhythm == RhythmMatch::Scaled);
    auto rr = hitsIn(hits, "R");
    CHECK(rr.size() == 1 && rr[0].form == MotifForm::Retrograde && rr[0].transposition == 2 && rr[0].rhythm == RhythmMatch::Free);
    auto q = hitsIn(hits, "Q");
    CHECK(q.size() == 1 && q[0].form == MotifForm::RetrogradeInversion && q[0].transposition == 9 && q[0].rhythm == RhythmMatch::Exact &&
          q[0].tag == "HOOK");
    CHECK(hitsIn(hits, "N").empty() && hitsIn(hits, "D").empty() && hitsIn(hits, "C").empty());
    auto l = hitsIn(hits, "L");
    CHECK(l.size() == 2 && l[0].start == 0 && l[1].start == 1920 && l[0].rhythm == RhythmMatch::Exact);

    // A symmetric motif (intervals +2 +3 +2: prime == retrograde inversion) is counted in both forms at the same place.
    auto sym = motifShape({"SYM", "MOTIF C4 D4 F4 G4; RHYTHM 1/4 1/4 1/4 1/4"});
    CHECK(sym.ok());
    Composition cs;
    cs.tracks.push_back(lineTrack(cs, "S", TrackRole::Lead, 0, {64, 66, 69, 71}, {0, 480, 960, 1440}));
    const auto symHits = findMotif(sym.value(), cs, 0);
    CHECK(symHits.size() == 2 && symHits[0].start == 0 && symHits[1].start == 0);
    CHECK(symHits[0].form == MotifForm::Prime && symHits[0].transposition == 4);
    // RI form anchored on C4: inversion C4 Bb3 G3 F3 reversed = F3 G3 Bb3 C4, so E4 is 11 semitones above F3.
    CHECK(symHits[1].form == MotifForm::RetrogradeInversion && symHits[1].transposition == 11);

    // A too-short motif is never searched.
    auto two = motifShape({"TWO", "MOTIF C4 D4; RHYTHM 1/4 1/4"});
    CHECK(two.ok() && findMotif(two.value(), c, 0).empty());
    return 0;
}

// ---------------- curves ----------------

int checkCurves() {
    using O = std::optional<double>;
    AlbumCurve flat = albumCurve("x", "u", {O(1.0), O(1.0), O(2.0), O(1.0)});
    CHECK(flat.directions == "=ud" && flat.directionChanges == 1 && flat.peak == std::size_t{2} && flat.trough == std::size_t{0});
    CHECK(nearOpt(flat.range, 1.0) && flat.differences.size() == 3 && nearOpt(flat.differences[0], 0.0));
    AlbumCurve gaps = albumCurve("x", "u", {O(1.0), O(2.0), std::nullopt, O(1.0), O(0.0)});
    CHECK(gaps.directions == "u??d" && gaps.directionChanges == 1 && !gaps.differences[1] && !gaps.differences[2]);
    CHECK(gaps.peak == std::size_t{1} && gaps.trough == std::size_t{4} && nearOpt(gaps.range, 2.0));
    AlbumCurve zig = albumCurve("x", "u", {O(0.1), O(0.9), O(0.2), O(0.8)});
    CHECK(zig.directions == "udu" && zig.directionChanges == 2);
    AlbumCurve none = albumCurve("x", "u", {std::nullopt, std::nullopt});
    CHECK(none.directions == "?" && !none.peak && !none.trough && !none.range && none.directionChanges == 0);
    AlbumCurve empty = albumCurve("x", "u", {});
    CHECK(empty.directions.empty() && empty.differences.empty() && !empty.peak);
    AlbumCurve tiny = albumCurve("x", "u", {O(0.5), O(0.5 + 1e-12)});
    CHECK(tiny.directions == "=");

    // Synthetic album: hand-computed readings for 3 tracks (the last has no song version).
    auto fx = fixtureAlbum();
    CHECK(fx.ok());
    Album a = fx.value();
    a.tracks.resize(3);
    std::vector<TrackReadings> rd(3);
    rd[0].trackId = a.tracks[0].id; rd[0].measured = true; rd[0].notesPerSecond = 2.0; rd[0].planEnergy = 0.6; rd[0].meanVelocity = 80.0; rd[0].tempo = 120;
    rd[1].trackId = a.tracks[1].id; rd[1].measured = true; rd[1].notesPerSecond = 4.0; rd[1].planEnergy = 0.8; rd[1].meanVelocity = 100.0; rd[1].tempo = 90;
    rd[2] = plannedReadings(a.tracks[2]);
    for (auto& x : rd) x.energy = combinedEnergy(x);
    // Hand: (0.6 + 2/32 + 80/127) / 3 = 0.430807; (0.8 + 4/32 + 100/127) / 3 = 0.570801; planned ignition 0.82.
    const double e0 = (0.6 + 2.0 / 32.0 + 80.0 / 127.0) / 3.0, e1 = (0.8 + 4.0 / 32.0 + 100.0 / 127.0) / 3.0;
    CHECK(near(rd[0].energy, 0.430807) && near(rd[1].energy, 0.570801) && near(rd[2].energy, 0.82) && rd[2].tempo == 116);
    auto m = measureAlbum(a, rd, {nullptr, nullptr, nullptr});
    CHECK_MSG(m.ok(), m.ok() ? "" : m.error().message);
    CHECK(m->curves.size() == 4 && m->curves[0].id == "energy" && m->curves[1].id == "plan_energy" && m->curves[2].id == "tempo" &&
          m->curves[3].id == "density");
    const AlbumCurve& en = m->curves[0];
    CHECK(nearOpt(en.values[0], e0, 1e-9) && nearOpt(en.values[1], e1, 1e-9) && nearOpt(en.values[2], 0.82, 1e-9));
    CHECK(en.directions == "uu" && en.peak == std::size_t{2} && en.trough == std::size_t{0} && nearOpt(en.range, 0.82 - e0, 1e-9) &&
          en.directionChanges == 0);
    const AlbumCurve& pe = m->curves[1];
    CHECK(nearOpt(pe.values[0], 0.6) && nearOpt(pe.values[1], 0.8) && !pe.values[2] && pe.directions == "u?" && nearOpt(pe.differences[0], 0.2));
    const AlbumCurve& te = m->curves[2];
    CHECK(nearOpt(te.values[0], 120) && nearOpt(te.values[1], 90) && nearOpt(te.values[2], 116) && te.directions == "du" &&
          te.directionChanges == 1 && te.peak == std::size_t{0} && te.trough == std::size_t{1} && nearOpt(te.range, 30));
    const AlbumCurve& de = m->curves[3];
    CHECK(nearOpt(de.values[0], 2.0) && nearOpt(de.values[1], 4.0) && !de.values[2] && de.directions == "u?" && nearOpt(de.range, 2.0) &&
          de.peak == std::size_t{1} && de.trough == std::size_t{0});
    // No song versions: no track searched, coverage absent, no motif recurs.
    for (const auto& mr : m->motifs) {
        CHECK(mr.tracksWith == 0 && !mr.recurring && mr.tracks.size() == 3);
        for (const auto& t : mr.tracks) CHECK(!t.searched);
    }
    bool sawCoverage = false;
    for (const auto& s : m->summary)
        if (s.id == "album.motif_track_coverage") sawCoverage = !s.value.has_value();
    CHECK(sawCoverage);

    // Size mismatch.
    auto bad = measureAlbum(a, rd, {nullptr});
    CHECK(!bad.ok() && bad.error().code == "ws.album.metrics");
    auto bad2 = measureAlbum(a, {rd[0]}, {nullptr, nullptr, nullptr});
    CHECK(!bad2.ok() && bad2.error().code == "ws.album.metrics");
    // Empty album and empty bible.
    Album e = a;
    e.tracks.clear();
    e.bible.motifs.clear();
    auto em = measureAlbum(e, {}, {});
    CHECK(em.ok() && em->motifs.empty() && em->order.empty() && em->curves.size() == 4 && em->curves[0].values.empty());
    return 0;
}

// ---------------- fixture EP ----------------

const std::map<std::string, std::string> kFiles = {
    {"ignition", "01_ignition.mgl"}, {"long-watch", "02_long_watch.mgl"}, {"squall-line", "03_squall_line.mgl"}, {"first-light", "04_first_light.mgl"}};

const MotifTrackResult* trackOf(const MotifRecurrence& m, const std::string& id) {
    for (const auto& t : m.tracks)
        if (t.trackId == id) return &t;
    return nullptr;
}

bool hasTag(const MotifTrackResult& t, const std::string& tag) { return std::find(t.tags.begin(), t.tags.end(), tag) != t.tags.end(); }

std::size_t form(const MotifTrackResult& t, MotifForm f) { return t.byForm[static_cast<std::size_t>(f)]; }
std::size_t rhythm(const MotifTrackResult& t, RhythmMatch r) { return t.byRhythm[static_cast<std::size_t>(r)]; }

int checkFixtureEp() {
    auto a = fixtureAlbum();
    CHECK(a.ok());
    std::vector<Composition> scores;
    std::vector<mgl::Document> plans;
    scores.reserve(4);
    plans.reserve(4);
    for (const auto& t : a->tracks) {
        auto parsed = mgl::parseText(readFile(gFixtures / kFiles.at(t.id)));
        CHECK_MSG(parsed.ok(), t.id);
        mgl::CompileOptions o;
        o.seed = 1;
        auto compiled = mgl::compile(*parsed.document, o);
        CHECK_MSG(compiled.ok(), t.id);
        plans.push_back(*parsed.document);
        scores.push_back(*compiled.composition);
    }
    std::vector<TrackReadings> rd;
    std::vector<const Composition*> ptrs;
    for (std::size_t i = 0; i < a->tracks.size(); ++i) {
        rd.push_back(measuredReadings(a->tracks[i], scores[i], &plans[i]));
        ptrs.push_back(&scores[i]);
    }
    const auto t0 = std::chrono::steady_clock::now();
    auto m = measureAlbum(a.value(), rd, ptrs);
    const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    CHECK_MSG(m.ok(), m.ok() ? "" : m.error().message);
    std::fprintf(stderr, "fixture EP measured in %.4f s\n", secs);
    CHECK(secs < 1.0);
    CHECK((m->order == std::vector<std::string>{"first-light", "squall-line", "ignition", "long-watch"}));
    CHECK(m->motifs.size() == 2 && m->motifs[0].name == "BEACON" && m->motifs[1].name == "TIDE");
    for (const auto& mr : m->motifs) {
        std::fprintf(stderr, "%s: %zu track(s)\n", mr.name.c_str(), mr.tracksWith);
        for (const auto& t : mr.tracks)
            std::fprintf(stderr, "  %-12s hits %3zu prime %3zu inv %3zu retro %3zu ri %3zu | exact %3zu scaled %3zu free %3zu\n", t.trackId.c_str(), t.hits,
                         t.byForm[0], t.byForm[1], t.byForm[2], t.byForm[3], t.byRhythm[0], t.byRhythm[1], t.byRhythm[2]);
    }

    // BEACON: stated in ignition (prime and inversion), squall-line (inverted and transposed) and first-light
    // (transposed and augmented); not in long-watch.
    const MotifRecurrence& beacon = m->motifs[0];
    CHECK(beacon.status == "searched" && beacon.notes == 9 && beacon.recurring && beacon.tracksWith == 3);
    const auto* bIgn = trackOf(beacon, "ignition");
    const auto* bSq = trackOf(beacon, "squall-line");
    const auto* bFl = trackOf(beacon, "first-light");
    const auto* bLw = trackOf(beacon, "long-watch");
    CHECK(bIgn && bSq && bFl && bLw);
    CHECK(form(*bIgn, MotifForm::Prime) > 0 && form(*bIgn, MotifForm::Inversion) > 0 && hasTag(*bIgn, "HOOK") && hasTag(*bIgn, "BRIDGE_LINE"));
    CHECK(rhythm(*bIgn, RhythmMatch::Exact) > 0);
    CHECK(form(*bSq, MotifForm::Inversion) > 0 && hasTag(*bSq, "HOOK3"));
    CHECK(form(*bFl, MotifForm::Prime) > 0 && rhythm(*bFl, RhythmMatch::Scaled) > 0 && hasTag(*bFl, "ANTHEM"));
    CHECK(bLw->searched && bLw->hits == 0);
    // The first-light example hit: BEACON_G = BEACON up 5, augmented x2.
    bool sawUp5 = false;
    for (const auto& h : bFl->examples) sawUp5 = sawUp5 || (h.form == MotifForm::Prime && h.transposition == 5 && h.rhythm == RhythmMatch::Scaled);
    CHECK(sawUp5);

    // TIDE: in all 4 tracks; long-watch down 3 exact and augmented (scaled); squall-line up 2; first-light up 5.
    const MotifRecurrence& tide = m->motifs[1];
    CHECK(tide.recurring && tide.tracksWith == 4);
    const auto* tLw = trackOf(tide, "long-watch");
    CHECK(tLw && form(*tLw, MotifForm::Prime) > 0 && rhythm(*tLw, RhythmMatch::Exact) > 0 && rhythm(*tLw, RhythmMatch::Scaled) > 0);
    CHECK(hasTag(*tLw, "HOOK2") && hasTag(*tLw, "EBB_LINE"));
    bool sawDown3 = false;
    for (const auto& h : tLw->examples) sawDown3 = sawDown3 || h.transposition == -3;
    CHECK(sawDown3);
    CHECK(form(*trackOf(tide, "squall-line"), MotifForm::Prime) > 0 && form(*trackOf(tide, "first-light"), MotifForm::Prime) > 0 &&
          form(*trackOf(tide, "ignition"), MotifForm::Prime) > 0);

    // Summary.
    std::map<std::string, AlbumMetricValue> s;
    for (const auto& v : m->summary) s[v.id] = v;
    CHECK(nearOpt(s["album.motif_track_coverage"].value, 1.0) && s["album.motif_track_coverage"].kind == "guard");
    CHECK(nearOpt(s["album.recurring_motifs"].value, 2.0));
    CHECK(nearOpt(s["album.motif_spread.BEACON"].value, 0.75) && nearOpt(s["album.motif_spread.TIDE"].value, 1.0));
    CHECK(nearOpt(s["album.tempo_range"].value, 40.0) && nearOpt(s["album.tempo_direction_changes"].value, 1.0));

    // Curves: hand-computed bar-weighted plan ENERGY and plan tempo (research.md oracle).
    const AlbumCurve& pe = m->curves[1];
    CHECK(nearOpt(pe.values[0], 31.0 / 60.0) && nearOpt(pe.values[1], 74.8 / 96.0) && nearOpt(pe.values[2], 78.8 / 96.0) && nearOpt(pe.values[3], 31.6 / 68.0));
    CHECK(nearOpt(pe.values[0], 0.516667) && nearOpt(pe.values[1], 0.779167) && nearOpt(pe.values[2], 0.820833) && nearOpt(pe.values[3], 0.464706));
    CHECK(pe.directions == "uud" && pe.peak == std::size_t{2} && pe.trough == std::size_t{3} && pe.directionChanges == 1);
    CHECK(nearOpt(pe.differences[0], 0.2625) && nearOpt(pe.differences[1], 0.041667) && nearOpt(pe.differences[2], -0.356127));
    CHECK(nearOpt(pe.range, 0.356127));
    const AlbumCurve& te = m->curves[2];
    CHECK(nearOpt(te.values[0], 84) && nearOpt(te.values[1], 124) && nearOpt(te.values[2], 116) && nearOpt(te.values[3], 92));
    CHECK(te.directions == "udd" && te.peak == std::size_t{1} && te.trough == std::size_t{0} && nearOpt(te.range, 40));
    CHECK(nearOpt(te.differences[0], 40) && nearOpt(te.differences[1], -8) && nearOpt(te.differences[2], -24));
    // Energy and density curves carry the MG-629 readings unchanged.
    for (std::size_t i = 0; i < 4; ++i) {
        CHECK(nearOpt(m->curves[0].values[i], rd[i].energy, 1e-12));
        CHECK(rd[i].notesPerSecond && nearOpt(m->curves[3].values[i], *rd[i].notesPerSecond, 1e-12));
    }
    std::fprintf(stderr, "density n/s: %.3f %.3f %.3f %.3f energy: %.4f %.4f %.4f %.4f\n", *rd[0].notesPerSecond, *rd[1].notesPerSecond,
                 *rd[2].notesPerSecond, *rd[3].notesPerSecond, rd[0].energy, rd[1].energy, rd[2].energy, rd[3].energy);

    // One track without a song version: not searched; BEACON still recurs (ignition + squall-line).
    std::vector<const Composition*> partial = ptrs;
    partial[0] = nullptr;
    std::vector<TrackReadings> rd2 = rd;
    rd2[0] = plannedReadings(a->tracks[0]);
    auto m2 = measureAlbum(a.value(), rd2, partial);
    CHECK(m2.ok() && m2->motifs[0].tracksWith == 2 && m2->motifs[0].recurring && !m2->motifs[0].tracks[0].searched);
    CHECK(!m2->curves[3].values[0] && nearOpt(m2->curves[0].values[0], 0.52) && m2->curves[3].directions.substr(0, 1) == "?");

    // Determinism and JSON.
    auto again = measureAlbum(a.value(), rd, ptrs);
    CHECK(again.ok() && albumMetricsToJson(again.value()).dump() == albumMetricsToJson(m.value()).dump());
    Json j = albumMetricsToJson(m.value());
    CHECK(j["schema"].asString() == "mg.album.metrics/1");
    CHECK(j["motifs"].asArray().size() == 2 && j["motifs"].asArray()[0]["recurring"].asBool());
    CHECK(j["motifs"].asArray()[0]["tracks_with"].asInt() == 3);
    CHECK(j["curves"].asArray()[2]["directions"].asString() == "udd");
    CHECK(j["note"].asString().find("not quality") != std::string::npos);
    return 0;
}

int checkSpecs() {
    const auto& specs = albumMetricSpecs();
    CHECK(specs.size() >= 7);
    for (const auto& s : specs) {
        CHECK(s.id.rfind("album.", 0) == 0);
        CHECK(s.kind == "guard" || s.kind == "descriptor");
        CHECK(!s.formula.empty() && !s.units.empty() && !s.direction.empty());
        CHECK(s.direction.find("better") == std::string::npos && s.direction.find("worse") == std::string::npos);
    }
    return 0;
}

int runAll() {
    std::fprintf(stderr, "running checkShapes\n");
    if (checkShapes()) return 1;
    std::fprintf(stderr, "running checkSearch\n");
    if (checkSearch()) return 1;
    std::fprintf(stderr, "running checkCurves\n");
    if (checkCurves()) return 1;
    std::fprintf(stderr, "running checkFixtureEp\n");
    if (checkFixtureEp()) return 1;
    std::fprintf(stderr, "running checkSpecs\n");
    if (checkSpecs()) return 1;
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(album_metrics_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: album_metrics_check <tests/fixtures/album>\n");
        return 2;
    }
    gFixtures = fs::path(argv[1]);
    try {
        if (runAll()) return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "unexpected exception: %s\n", e.what());
        return 1;
    }
    std::printf("album_metrics_check: OK\n");
    return 0;
}
