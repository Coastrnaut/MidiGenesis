// MG-2651 (extends MG-680): development checks report.
//   ac01 backlog.r8_378.ac01 a planted label is read against the detector's finding; each wrong field is named.
//   ac02 backlog.r8_378.ac02 a motif traced across two albums; false hits within and across counted apart.
//   ac03 backlog.r8_378.ac03 misses and false hits beside a seeded chance baseline; same seed, same bytes.
//   ac04 backlog.r8_378.ac04 the report's claim is static, limited to the named fixture and evidence.
//   ac05 backlog.r8_378.ac05 inversion class through the same detector; MG-680's report unchanged.
// Hand-built 16-bar songs (the MG-680 test's layout); Qt-free, offline.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/development_checks.h"

using namespace mg;
using namespace mg::analysis;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                         \
    do {                                                                           \
        if (!(cond)) {                                                             \
            std::fprintf(stderr, "FAIL %s (%s:%d)\n", what, __FILE__, __LINE__); \
            ++g_failures;                                                          \
        }                                                                          \
    } while (0)

constexpr Tick kBar = 1920;

Note mk(Tick s, Tick d, int p) {
    Note n;
    n.start = s;
    n.duration = d;
    n.pitch = p;
    n.velocity = 90;
    return n;
}

std::vector<Note> motif() { return {mk(0, 480, 72), mk(480, 240, 76), mk(720, 240, 79), mk(960, 480, 77)}; }

std::vector<Note> shifted(const std::vector<Note>& m, Tick at, int semis) {
    std::vector<Note> out;
    for (const auto& n : m) out.push_back(mk(n.start + at, n.duration, n.pitch + semis));
    return out;
}

// LEAD with `head` (the motif at bar 1, or filler), `extra` notes and a whole-note filler in every other bar; BASS; C chords.
Composition song(bool withMotif, const std::vector<Note>& extra, std::vector<StableId>* extraIds = nullptr) {
    Composition c;
    c.timeMap.setMeter(0, 4, 4);
    c.timeMap.setTempo(0, 120);
    c.sections.push_back(Section{"A", "verse", 0, 16, 0.5, 0.5, false});
    Track lead;
    lead.id = c.allocateId();
    lead.name = "LEAD";
    lead.role = TrackRole::Lead;
    if (withMotif)
        for (auto n : motif()) { n.id = c.allocateId(); lead.notes.push_back(n); }
    for (auto n : extra) {
        n.id = c.allocateId();
        if (extraIds) extraIds->push_back(n.id);
        lead.notes.push_back(n);
    }
    for (int b = withMotif ? 1 : 0; b < 16; ++b) {
        const Tick a = b * kBar, e = a + kBar;
        const bool used = std::any_of(extra.begin(), extra.end(), [&](const Note& n) { return n.start < e && n.end() > a; });
        if (!used) { Note n = mk(a, kBar, 60); n.id = c.allocateId(); lead.notes.push_back(n); }
    }
    lead.sortEvents();
    c.tracks.push_back(lead);
    Track bass;
    bass.id = c.allocateId();
    bass.name = "BASS";
    bass.role = TrackRole::Bass;
    bass.channel = 2;
    for (int b = 0; b < 16; ++b) { Note n = mk(b * kBar, kBar, 36); n.id = c.allocateId(); bass.notes.push_back(n); }
    c.tracks.push_back(bass);
    for (int b = 0; b < 16; ++b) c.chords.push_back(ChordEvent{b * kBar, kBar, "C", "I", 0, {0, 4, 7}, -1, false});
    return c;
}

bool has(const LabelCheck& c, const std::string& m) { return std::find(c.mismatches.begin(), c.mismatches.end(), m) != c.mismatches.end(); }

void ac01() {
    std::vector<StableId> ids;
    const auto s = song(true, shifted(motif(), 4 * kBar, 5), &ids);
    PlantedLabel good{"transposed", "LEAD", 5, 1, 5, ids};
    const auto ok = checkPlantedLabel(s, motif(), good);
    EXPECT(ok.mismatches.empty() && ok.finding.has_value(), "correct label: no mismatch");
    auto l = good;
    l.type = "augmented";
    EXPECT(has(checkPlantedLabel(s, motif(), l), "type"), "wrong type named");
    l = good;
    l.semitones = 7;
    EXPECT(has(checkPlantedLabel(s, motif(), l), "semitones"), "wrong semitones named");
    l = good;
    l.noteIds.pop_back();
    EXPECT(has(checkPlantedLabel(s, motif(), l), "note_change"), "wrong note ids named");
    l = good;
    l.beat = 2;  // still inside the finding's span, other onset
    EXPECT(has(checkPlantedLabel(s, motif(), l), "locator"), "wrong locator named");
    l = good;
    l.bar = 9;  // filler only
    EXPECT(has(checkPlantedLabel(s, motif(), l), "missing"), "no finding: missing");
}

std::vector<AlbumSong> albums() {
    std::vector<AlbumSong> v;
    v.push_back({"A", "a1", song(true, shifted(motif(), 4 * kBar, 2)), true});
    v.push_back({"A", "a2", song(false, {}), false});
    v.push_back({"B", "b1", song(false, shifted(motif(), 8 * kBar, 0)), true});
    v.push_back({"B", "b2", song(false, shifted(motif(), 4 * kBar, 3)), false});  // planted, unlabelled
    return v;
}

void ac02() {
    const auto t = traceAlbums(albums(), "A", motif());
    EXPECT(t.songs.size() == 4, "four songs traced");
    if (t.songs.size() == 4) {
        EXPECT(t.songs[0].hits >= 1 && t.songs[2].hits >= 1 && t.songs[3].hits >= 1 && t.songs[1].hits == 0, "hits per song");
    }
    EXPECT(t.unlabelledWithin == 1 && t.unlabelledAcross == 1, "unlabelled split by album");
    EXPECT(t.falseHitsWithin == 0 && t.falseHitsAcross == 1, "planted unlabelled copy is a false hit across albums");
    EXPECT(t.rateWithin && *t.rateWithin == 0.0 && t.rateAcross && *t.rateAcross == 1.0, "rates");
    std::vector<AlbumSong> only = {albums()[0]};
    const auto t2 = traceAlbums(only, "A", motif());
    EXPECT(!t2.rateWithin && !t2.rateAcross, "empty groups: null rates");
}

void ac03() {
    const auto songs = albums();
    const auto e = detectionError(songs, motif(), 50, 11);
    EXPECT(e.labelled == 2 && e.misses == 0 && e.unlabelled == 2 && e.falseHits == 1, "counts from independent labels");
    EXPECT(e.missRate && *e.missRate == 0.0 && e.falseHitRate && *e.falseHitRate == 0.5, "rates");
    EXPECT(e.chance.patterns == 50 && e.chance.pairs == 200 && e.chance.rate.has_value(), "chance baseline beside the rates");
    const auto t = traceAlbums(songs, "A", motif());
    const Claim c{"mg2651 four-song fixture", {"backlog.r8_378.ac03"}};
    auto j1 = developmentChecksJson(t, e, c);
    auto j2 = developmentChecksJson(t, detectionError(songs, motif(), 50, 11), c);
    EXPECT(j1.ok() && j2.ok() && j1.value().dump() == j2.value().dump(), "same seed, same bytes");
    EXPECT(j1.ok() && j1.value()["error"]["chance"]["seed"].asString() == "11", "seed recorded");
}

void ac04() {
    const auto songs = albums();
    const auto t = traceAlbums(songs, "A", motif());
    const auto e = detectionError(songs, motif(), 5, 3);
    auto j = developmentChecksJson(t, e, Claim{"mg2651 four-song fixture", {"backlog.r8_378.ac01", "backlog.r8_378.ac02"}});
    EXPECT(j.ok(), "report built");
    if (j.ok()) {
        EXPECT(j.value()["schema"].asString() == kDevelopmentChecksSchema, "schema");
        EXPECT(j.value()["claim"]["kind"].asString() == "static" && j.value()["claim"]["fixture"].asString() == "mg2651 four-song fixture",
               "static claim with fixture");
        EXPECT(j.value()["claim"]["evidence"].dump() == "[\"backlog.r8_378.ac01\",\"backlog.r8_378.ac02\"]", "evidence names");
    }
    auto bad = developmentChecksJson(t, e, Claim{"", {}});
    EXPECT(!bad.ok() && bad.error().code == "development.checks.scope", "empty fixture refused");
}

void ac05() {
    std::vector<Note> inv;
    for (const auto& n : motif()) inv.push_back(mk(n.start + 8 * kBar, n.duration, 2 * 72 - n.pitch));
    const auto s = song(true, inv);
    const auto before = detectDevelopments(s, motif());
    EXPECT(before.ok(), "MG-680 runs");
    const std::string json1 = before.ok() ? developmentReportJson(before.value()).dump() : "";
    auto h = detectInversions(s, motif());
    EXPECT(h.ok(), "inversion search runs");
    if (h.ok()) {
        const bool at9 = std::any_of(h.value().begin(), h.value().end(), [](const InversionHit& x) { return x.bar == 9 && x.track == "LEAD"; });
        EXPECT(at9, "inverted hit at bar 9");
    }
    if (before.ok())
        for (const auto& o : before.value().occurrences)
            EXPECT(!(o.bar == 9 && !o.source && o.type != "fragmented"), "prime search does not report the inversion as a whole hit");
    const auto after = detectDevelopments(s, motif());
    EXPECT(after.ok() && developmentReportJson(after.value()).dump() == json1, "MG-680 report unchanged");
    std::vector<Note> high = motif();
    high[0].pitch = 10;  // axis 10: 76 mirrors to -56
    auto r = detectInversions(s, high);
    EXPECT(!r.ok() && r.error().code == "development.checks.inversion_range", "range refused");
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2651_development_checks_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: mg2651_development_checks_check <ac01..ac05>\n");
        return 2;
    }
    const std::string ac = argv[1];
    if (ac == "ac01") ac01();
    else if (ac == "ac02") ac02();
    else if (ac == "ac03") ac03();
    else if (ac == "ac04") ac04();
    else if (ac == "ac05") ac05();
    else {
        std::fprintf(stderr, "unknown case %s\n", ac.c_str());
        return 2;
    }
    if (g_failures) return 1;
    std::printf("mg2651_development_checks_check %s: OK\n", ac.c_str());
    return 0;
}
