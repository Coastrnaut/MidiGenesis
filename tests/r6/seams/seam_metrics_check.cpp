// MG-756 (R6-014) core.r6_seam_metrics: the seam metrics of the frozen contract
// (docs/lab/engineering/rounds/round6/contracts/seam-metrics.md).
//   (a) the contract's worked example gives its stated values (pitch jump 9, density step 1/6, continuity 0.2, PAC,
//       closing long note 1, closing tonic 1) and the notes_only key is C major; song values equal the boundary values;
//   (b) replacing the declared chord map by IV then ii leaves every value unchanged (realised mode only);
//   (c) one section -> zero boundaries, every song value unknown no_boundary (never 0);
//   (d) no melody before the boundary -> no_melody_before for pitch jump, long note and tonic;
//   (e) percussion only across a boundary -> density defined, pitch jump and continuity unknown;
//   (f) the report carries cadence_scope, cadence_scope_flags and the consumer rule;
//   (g) the 24 plan item 004 songs: boundaries = distinct section starts after tick 0, six entries per boundary;
//   (h) byte-identical JSON on a second run;
//   (i) the registry holds the six ids, family seam, descriptors with unchecked cards, after the song family.
// Red-team fixes (specs/756-*/redteam-dispositions.md):
//   (j) M5 value tests: a four-boundary fixture with hand-computed values where the binary metrics are not all 1
//       (DC and PC score 0, HC and IAC score 1, a 16-semitone jump, a short and a non-tonic closing note, mixed
//       defined and undefined boundaries), the >12 cap, no_melody_after, no_harmony_after, silent_both and the
//       section tie-breaks;
//   (k) M5 mutation self-tests: an always-1, an always-0, a first-boundary-only and an undefined-as-0 implementation
//       (planted by rewriting the real report) each fail the (j) oracle;
//   (l) M4 scored notes: a humanised copy (onsets, durations and velocities moved) keeps every identity hash and
//       changes the note-list hashes;
//   (m) B4 behaviour freeze: the sha256 of the hand-built fixtures' report JSON equals fixture_reports_sha256 of the
//       last deviation in seam-metrics.frozen.json (a planted change to the measure or its checker fails here).
// Usage: r6_seam_metrics_check <R6-004 songs dir> <seam-metrics.frozen.json>
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "../theory/cadence/cadence_support.h"
#include "midigenesis/core/project.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/seam_metrics.h"

namespace {
using namespace mg;
using namespace mg::analysis;

int failures = 0;
void fail(const std::string& what) {
    if (failures < 80) std::printf("FAIL %s\n", what.c_str());
    ++failures;
}
#define EXPECT(cond, what) do { if (!(cond)) fail(what); } while (0)

void addNote(Track& t, Composition& c, Tick start, Tick dur, int pitch) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.velocity = 80;
    t.notes.push_back(n);
}

Track makeTrack(Composition& c, const std::string& name, TrackRole role, int channel) {
    Track t;
    t.id = c.allocateId();
    t.name = name;
    t.role = role;
    t.channel = channel;
    return t;
}

Section section(const std::string& label, int startBar, int bars) {
    Section s;
    s.label = label;
    s.type = "custom";
    s.startBar = startBar;
    s.bars = bars;
    return s;
}

void addChord(Composition& c, Tick start, Tick dur, const std::string& roman, int root, std::vector<int> pcs) {
    ChordEvent e;
    e.start = start;
    e.duration = dur;
    e.roman = roman;
    e.symbol = roman;
    e.root = root;
    e.pitchClasses = std::move(pcs);
    c.chords.push_back(e);
}

// The contract's worked example: 4/4, Q = 480, sections A (bars 1-2) and B (bars 3-4).
Composition workedExample() {
    Composition c;
    c.timeMap = TimeMap(480);
    c.key = KeySignature{0, "major"};
    c.keyDeclared = true;
    const Tick W = 1920;
    Track lead = makeTrack(c, "Lead", TrackRole::Lead, 0);
    addNote(lead, c, 0, W, 74);           // D5
    addNote(lead, c, W, W, 72);           // C5
    addNote(lead, c, 2 * W, 960, 81);     // A5 half
    addNote(lead, c, 2 * W + 960, 960, 79);  // G5 half
    addNote(lead, c, 3 * W, W, 79);       // G5
    Track pad = makeTrack(c, "Pad", TrackRole::Pad, 1);
    for (int p : {55, 59, 62}) addNote(pad, c, 0, W, p);      // G3 B3 D4
    for (int p : {60, 64, 67}) addNote(pad, c, W, W, p);      // C4 E4 G4
    for (int p : {53, 57, 60}) addNote(pad, c, 2 * W, W, p);  // F3 A3 C4
    for (int p : {60, 64, 67}) addNote(pad, c, 3 * W, W, p);  // C4 E4 G4
    Track bass = makeTrack(c, "Bass", TrackRole::Bass, 2);
    addNote(bass, c, 0, W, 43);      // G2
    addNote(bass, c, W, W, 48);      // C3
    addNote(bass, c, 2 * W, W, 41);  // F2
    addNote(bass, c, 3 * W, W, 48);  // C3
    for (auto* t : {&lead, &pad, &bass}) {
        t->sortEvents();
        c.tracks.push_back(std::move(*t));
    }
    c.sections = {section("A", 0, 2), section("B", 2, 2)};
    addChord(c, 0, W, "V", 7, {7, 11, 2});
    addChord(c, W, W, "I", 0, {0, 4, 7});
    addChord(c, 2 * W, W, "IV", 5, {5, 9, 0});
    addChord(c, 3 * W, W, "I", 0, {0, 4, 7});
    return c;
}

bool near(double a, double b) { return std::fabs(a - b) <= 1e-9; }

double val(const SeamBoundary& b, const std::string& id) {
    auto it = b.values.find(id);
    return it == b.values.end() ? std::nan("") : it->second;
}
std::string why(const SeamBoundary& b, const std::string& id) {
    auto it = b.unknown.find(id);
    return it == b.unknown.end() ? std::string() : it->second;
}

// (j) four boundaries, sections A..E of two bars each (bars 1-2, 3-4, 5-6, 7-8, 9-10), 4/4, Q = 480.
//   chords (pad triad + bass root): G Am | F C | C G | G C | C C
//   lead: D5 | A4 dotted half, E5 quarter | C4 | C5 | G4 | B4 half, D5 half | (rest) | (rest) | E5 | C5
//   boundary bar 3:  DC (V vi), jump E5->C4 = 16, E5 quarter: long 0, tonic 0, continuity {A,C,E}|{F,A,C} = 0.5,
//                    density 6/4 -> 5/4 = 1/6
//   boundary bar 5:  PC (IV I), jump C5->G4 = 5, C5 whole: long 1, tonic 1, continuity 1, density 5/4 -> 5/4 = 0
//   boundary bar 7:  HC (I V), no melody in D: no_melody_after, D5 half: long 1, tonic 0, continuity 1,
//                    density 6/4 -> 4/4 = 1/3
//   boundary bar 9:  IAC (V I, no top note), no melody before: pitch jump, long and tonic unknown, continuity 1,
//                    density 4/4 -> 5/4 = 0.2
Composition multiExample() {
    Composition c;
    c.timeMap = TimeMap(480);
    const Tick W = 1920;
    Track lead = makeTrack(c, "Lead", TrackRole::Lead, 0);
    addNote(lead, c, 0, W, 74);
    addNote(lead, c, W, 1440, 69);
    addNote(lead, c, W + 1440, 480, 76);
    addNote(lead, c, 2 * W, W, 60);
    addNote(lead, c, 3 * W, W, 72);
    addNote(lead, c, 4 * W, W, 67);
    addNote(lead, c, 5 * W, 960, 71);
    addNote(lead, c, 5 * W + 960, 960, 74);
    addNote(lead, c, 8 * W, W, 76);
    addNote(lead, c, 9 * W, W, 72);
    Track pad = makeTrack(c, "Pad", TrackRole::Pad, 1);
    Track bass = makeTrack(c, "Bass", TrackRole::Bass, 2);
    const std::vector<std::vector<int>> triads = {{55, 59, 62}, {57, 60, 64}, {53, 57, 60}, {60, 64, 67}, {60, 64, 67},
                                                  {55, 59, 62}, {55, 59, 62}, {60, 64, 67}, {60, 64, 67}, {60, 64, 67}};
    const std::vector<int> roots = {43, 45, 41, 48, 48, 43, 43, 48, 48, 48};
    for (int bar = 0; bar < 10; ++bar) {
        for (int p : triads[std::size_t(bar)]) addNote(pad, c, bar * W, W, p);
        addNote(bass, c, bar * W, W, roots[std::size_t(bar)]);
    }
    for (auto* t : {&lead, &pad, &bass}) {
        t->sortEvents();
        c.tracks.push_back(std::move(*t));
    }
    c.sections = {section("A", 0, 2), section("B", 2, 2), section("C", 4, 2), section("D", 6, 2), section("E", 8, 2)};
    return c;
}

const double U = std::nan("");  // unknown in the expectation tables
struct Expect {
    const char* subtype;
    double pitch, density, continuity, cadence, longNote, tonic;
};
const Expect kMulti[4] = {
    {"DC", 16, 1.0 / 6.0, 0.5, 0, 0, 0},
    {"PC", 5, 0, 1, 0, 1, 1},
    {"HC", U, 1.0 / 3.0, 1, 1, 1, 0},
    {"IAC", U, 0.2, 1, 1, U, U},
};
// Song raw values: mean over defined boundaries.
const double kMultiSong[6] = {10.5, (1.0 / 6.0 + 0 + 1.0 / 3.0 + 0.2) / 4, 3.5 / 4, 0.5, 2.0 / 3.0, 1.0 / 3.0};

// Number of mismatches of a report against the (j) oracle (quiet when `report` is false: mutation self-tests).
int multiMismatches(const SeamReport& r, bool report) {
    int bad = 0;
    auto miss = [&](const std::string& what) {
        if (report) fail("multi: " + what);
        ++bad;
    };
    if (r.boundaries.size() != 4) {
        miss("four boundaries, got " + std::to_string(r.boundaries.size()));
        return bad;
    }
    const auto& ids = seamMetricIds();
    for (std::size_t k = 0; k < 4; ++k) {
        const auto& b = r.boundaries[k];
        const Expect& e = kMulti[k];
        const double want[6] = {e.pitch, e.density, e.continuity, e.cadence, e.longNote, e.tonic};
        if (b.cadenceSubtype != e.subtype) miss("boundary " + std::to_string(k) + " subtype '" + b.cadenceSubtype + "' != " + e.subtype);
        for (std::size_t m = 0; m < 6; ++m) {
            auto it = b.values.find(ids[m]);
            if (std::isnan(want[m])) {
                if (it != b.values.end()) miss("boundary " + std::to_string(k) + " " + ids[m] + " should be unknown");
            } else if (it == b.values.end() || !near(it->second, want[m])) {
                miss("boundary " + std::to_string(k) + " " + ids[m] + " != " + std::to_string(want[m]));
            }
        }
    }
    for (std::size_t m = 0; m < 6; ++m) {
        const auto& v = r.song.at(ids[m]);
        if (v.unknown || !near(v.raw, kMultiSong[m])) miss("song raw " + ids[m] + " != " + std::to_string(kMultiSong[m]));
    }
    if (r.song.at("seam.pitch_jump").unknown || !near(r.song.at("seam.pitch_jump").value, 10.5 / 12.0)) miss("song pitch jump value 0.875");
    if (report) {
        if (why(r.boundaries[2], "seam.pitch_jump") != "no_melody_after") miss("bar 7 pitch jump reason no_melody_after");
        if (why(r.boundaries[3], "seam.closing_tonic") != "no_melody_before") miss("bar 9 tonic reason no_melody_before");
    }
    return bad;
}

enum class Mutant { AlwaysOne, AlwaysZero, FirstBoundaryOnly, UndefinedAsZero };

// (k) a planted wrong implementation, made by rewriting the real report the way that implementation would compute it.
SeamReport mutate(SeamReport r, Mutant m) {
    const std::set<std::string> binary = {"seam.cadence_at_boundary", "seam.closing_long_note", "seam.closing_tonic"};
    if (m == Mutant::AlwaysOne || m == Mutant::AlwaysZero)
        for (auto& b : r.boundaries)
            for (auto& [id, v] : b.values)
                if (binary.count(id)) v = m == Mutant::AlwaysOne ? 1.0 : 0.0;
    for (const auto& id : seamMetricIds()) {
        double sum = 0;
        int n = 0;
        for (std::size_t k = 0; k < r.boundaries.size(); ++k) {
            if (m == Mutant::FirstBoundaryOnly && k > 0) break;
            auto it = r.boundaries[k].values.find(id);
            if (it != r.boundaries[k].values.end()) sum += it->second;
            if (it != r.boundaries[k].values.end() || m == Mutant::UndefinedAsZero) ++n;
        }
        auto& v = r.song[id];
        v.raw = n ? sum / n : 0;
        v.value = id == "seam.pitch_jump" ? std::min(1.0, v.raw / 12.0) : v.raw;
        v.defined = n;
    }
    return r;
}

std::string fixtureReportsSha(const std::vector<Composition>& fixtures) {
    std::string all;
    for (const auto& c : fixtures) all += seamReportToJson(seamReport(c)).dump() + "\n";
    return sha256Hex(all);
}

void checkComplete(const SeamReport& r, const std::string& where) {
    for (const auto& b : r.boundaries) {
        std::set<std::string> ids;
        for (const auto& [k, v] : b.values) ids.insert(k);
        for (const auto& [k, v] : b.unknown) {
            EXPECT(!ids.count(k), where + ": id both defined and unknown: " + k);
            ids.insert(k);
            EXPECT(!v.empty(), where + ": empty unknown reason for " + k);
        }
        EXPECT(ids == std::set<std::string>(seamMetricIds().begin(), seamMetricIds().end()),
               where + ": boundary bar " + std::to_string(b.bar) + " lacks an entry for some seam metric");
    }
    EXPECT(r.song.size() == 6, where + ": song values for six ids");
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_seam_metrics_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("usage: r6_seam_metrics_check <R6-004 songs dir> <seam-metrics.frozen.json>\n");
        return 2;
    }
    // (a) worked example
    const Composition ex = workedExample();
    const SeamReport r = seamReport(ex);
    EXPECT(r.boundaries.size() == 1, "worked example: one boundary");
    EXPECT(r.key && r.key->tonic == 0 && r.key->scale == "major", "worked example: notes_only key C major");
    if (r.boundaries.size() == 1) {
        const auto& b = r.boundaries[0];
        EXPECT(b.tick == 3840 && b.bar == 3, "worked example: boundary tick 3840 bar 3");
        EXPECT(b.sectionBefore == "A" && b.sectionAfter == "B", "worked example: sections A | B");
        EXPECT(near(val(b, "seam.pitch_jump"), 9), "pitch jump 9");
        EXPECT(near(val(b, "seam.density_step"), 1.0 / 6.0), "density step 1/6");
        EXPECT(near(val(b, "seam.harmonic_continuity"), 0.2), "harmonic continuity 0.2");
        EXPECT(b.cadenceSubtype == "PAC" && near(val(b, "seam.cadence_at_boundary"), 1), "cadence PAC, got '" + b.cadenceSubtype + "' " + why(b, "seam.cadence_at_boundary"));
        EXPECT(near(val(b, "seam.closing_long_note"), 1), "closing long note 1");
        EXPECT(near(val(b, "seam.closing_tonic"), 1), "closing tonic 1");
        EXPECT(near(r.song.at("seam.pitch_jump").raw, 9) && near(r.song.at("seam.pitch_jump").value, 0.75), "song pitch jump raw 9, value 0.75");
        for (const auto& id : seamMetricIds())
            if (id != "seam.pitch_jump")
                EXPECT(!r.song.at(id).unknown && near(r.song.at(id).raw, val(b, id)), "song value equals the boundary value: " + id);
    }
    checkComplete(r, "worked example");
    // (b) chord-map swap
    {
        Composition swapped = ex;
        swapped.chords.clear();
        addChord(swapped, 0, 1920, "IV", 5, {5, 9, 0});
        addChord(swapped, 1920, 1920, "ii", 2, {2, 5, 9});
        addChord(swapped, 3840, 1920, "IV", 5, {5, 9, 0});
        addChord(swapped, 5760, 1920, "I", 0, {0, 4, 7});
        EXPECT(seamReportToJson(seamReport(swapped)).dump() == seamReportToJson(r).dump(), "chord-map swap changes nothing");
    }
    // (c) one section
    {
        Composition one = ex;
        one.sections = {section("A", 0, 4)};
        const auto o = seamReport(one);
        EXPECT(o.boundaries.empty(), "one section: no boundary");
        for (const auto& id : seamMetricIds())
            EXPECT(o.song.at(id).unknown && o.song.at(id).reason == "no_boundary", "one section: " + id + " unknown no_boundary");
        Composition none = ex;
        none.sections.clear();
        EXPECT(seamReport(none).boundaries.empty(), "no section: no boundary");
        // registry values are unknown, never 0
        for (const auto& v : computeAllMetrics(one))
            if (v.id.rfind("seam.", 0) == 0) EXPECT(v.unknown, "registry value unknown without boundary: " + v.id);
    }
    // (d) no melody before
    {
        Composition c = ex;
        auto& lead = c.tracks[0].notes;
        lead.erase(lead.begin(), lead.begin() + 2);  // section A has no melody
        const auto n = seamReport(c);
        if (n.boundaries.size() == 1) {
            const auto& b = n.boundaries[0];
            for (const char* id : {"seam.pitch_jump", "seam.closing_long_note", "seam.closing_tonic"})
                EXPECT(why(b, id) == "no_melody_before", std::string("no melody before: ") + id + " got '" + why(b, id) + "'");
        } else {
            fail("no melody before: one boundary");
        }
        checkComplete(n, "no melody before");
    }
    // (e) percussion only
    {
        Composition c;
        c.timeMap = TimeMap(480);
        Track d = makeTrack(c, "Drums", TrackRole::Drums, 9);
        for (int k = 0; k < 8; ++k) addNote(d, c, k * 480, 120, 36);
        for (int k = 8; k < 12; ++k) addNote(d, c, k * 960, 120, 38);
        c.tracks.push_back(d);
        c.sections = {section("A", 0, 2), section("B", 2, 4)};
        const auto p = seamReport(c);
        if (p.boundaries.size() == 1) {
            const auto& b = p.boundaries[0];
            EXPECT(b.values.count("seam.density_step"), "percussion: density defined");
            EXPECT(why(b, "seam.pitch_jump") == "no_melody_before", "percussion: pitch jump unknown");
            EXPECT(why(b, "seam.harmonic_continuity") == "no_harmony_before", "percussion: continuity unknown");
        } else {
            fail("percussion: one boundary");
        }
        checkComplete(p, "percussion");
    }
    // (f) scope fields
    {
        const Json j = seamReportToJson(r);
        EXPECT(j["schema"].asString() == "mg.seam_report/2", "schema mg.seam_report/2");
        EXPECT(j.contains("cadence_scope") && j["cadence_scope"].isString() && !j["cadence_scope"].asString().empty(), "cadence_scope present");
        EXPECT(j["cadence_scope_flags"].isArray(), "cadence_scope_flags present");
        EXPECT(j["consumer_rule"].asString().find("never pooled") != std::string::npos, "consumer rule stated");
        EXPECT(j["cadence_quantisation_guard"].asString() == "v2_onset_pre1", "seam report records the MG-885 guard");
        EXPECT(j["cadence_voice_separation"].asString() == "sep/1", "seam report records the MG-890 sep/1 voice separation");
    }
    // (g) plan item 004 songs
    std::vector<std::string> errors;
    const auto songs = cadtest::loadSongs(argv[1], errors);
    for (const auto& e : errors) fail(e);
    std::size_t total = 0, v1Unquantised = 0;
    for (const auto& s : songs) {
        // Expected count from the declared start bars alone (bar ticks are strictly increasing, so distinct start
        // bars after bar 0 are the distinct start ticks after tick 0; independent of the code's barToTick use).
        std::set<int> starts;
        for (const auto& sec : s.comp.sections)
            if (sec.startBar > 0) starts.insert(sec.startBar);
        const auto rep = seamReport(s.comp);
        EXPECT(rep.boundaries.size() == starts.size(), s.name + ": boundary count " + std::to_string(rep.boundaries.size()) + " != " + std::to_string(starts.size()));
        EXPECT(!starts.empty(), s.name + ": has boundaries");
        checkComplete(rep, s.name);
        total += rep.boundaries.size();
        // (n) MG-885 (seam deviation 2): onset-only guard after the pre/1 snap; off-grid note ends alone never put a
        // song out of scope. The version 1 guard (onsets and ends) is counted for the record only.
        EXPECT(rep.cadenceScope != "diagnostic_unquantised", s.name + ": diagnostic_unquantised under the v2 guard");
        if (auto v1 = theory::checkCadences(s.comp); v1.ok() && v1->realised.scope == "diagnostic_unquantised") ++v1Unquantised;
        // (h) determinism
        EXPECT(seamReportToJson(rep).dump() == seamReportToJson(seamReport(s.comp)).dump(), s.name + ": deterministic");
    }
    // (i) registry
    {
        const auto& reg = metricRegistry();
        std::size_t songEnd = 0, firstSeam = reg.size();
        for (std::size_t i = 0; i < reg.size(); ++i) {
            if (reg[i].family == "song") songEnd = i;
            if (reg[i].family == "seam" && firstSeam == reg.size()) firstSeam = i;
        }
        EXPECT(firstSeam > songEnd, "seam family after the song family");
        for (const auto& id : seamMetricIds()) {
            const auto* s = findMetricSpec(id);
            EXPECT(s && s->family == "seam" && s->kind == MetricKind::Descriptor && s->card.status == EvidenceStatus::Unchecked && !s->source.empty(),
                   "registry spec: " + id);
        }
        std::size_t inValues = 0;
        for (const auto& v : computeAllMetrics(ex))
            if (v.id.rfind("seam.", 0) == 0) ++inValues;
        EXPECT(inValues == 6, "computeAllMetrics holds the six seam values");
    }
    // (j) four-boundary values
    const Composition multi = multiExample();
    const SeamReport mr = seamReport(multi);
    EXPECT(mr.key && mr.key->tonic == 0 && mr.key->scale == "major", "multi: notes_only key C major");
    multiMismatches(mr, true);
    checkComplete(mr, "multi");
    // DC and PC count 0 and HC and IAC 1 in the registry song value too
    for (const auto& v : computeAllMetrics(multi))
        if (v.id == "seam.cadence_at_boundary") EXPECT(!v.unknown && near(v.raw, 0.5), "registry cadence value 0.5 (DC, PC = 0; HC, IAC = 1)");
    EXPECT(seamCadenceCounts("PAC") && seamCadenceCounts("IAC") && seamCadenceCounts("HC") && !seamCadenceCounts("PC") &&
               !seamCadenceCounts("DC") && !seamCadenceCounts("none") && !seamCadenceCounts(""),
           "seamCadenceCounts: PAC, IAC, HC only");
    // (k) mutation self-tests
    {
        const std::pair<Mutant, const char*> mutants[] = {{Mutant::AlwaysOne, "always-1"}, {Mutant::AlwaysZero, "always-0"},
                                                          {Mutant::FirstBoundaryOnly, "first-boundary-only"},
                                                          {Mutant::UndefinedAsZero, "undefined-as-0"}};
        for (const auto& [m, name] : mutants)
            EXPECT(multiMismatches(mutate(mr, m), false) > 0, std::string("mutation self-test: the ") + name + " implementation passed the value oracle");
        EXPECT(multiMismatches(mutate(mr, Mutant::AlwaysZero), false) > 0 && multiMismatches(mr, false) == 0, "mutation self-test baseline");
    }
    // >12 cap: the worked example with A5 raised to C7 (jump 24): raw 24, value 1
    {
        Composition c = ex;
        for (auto& n : c.tracks[0].notes)
            if (n.pitch == 81) n.pitch = 96;
        const auto report = seamReport(c);
        const auto& v = report.song.at("seam.pitch_jump");
        EXPECT(!v.unknown && near(v.raw, 24) && near(v.value, 1), "pitch jump cap: raw 24, value 1");
    }
    // no_melody_after and no_harmony_after: melody and harmony stop at the boundary, a pad note returns in bar 4
    {
        Composition c;
        c.timeMap = TimeMap(480);
        Track lead = makeTrack(c, "Lead", TrackRole::Lead, 0);
        addNote(lead, c, 0, 1920, 72);
        addNote(lead, c, 1920, 1920, 74);
        Track pad = makeTrack(c, "Pad", TrackRole::Pad, 1);
        addNote(pad, c, 5760, 1920, 60);
        c.tracks.push_back(lead);
        c.tracks.push_back(pad);
        c.sections = {section("A", 0, 2), section("B", 2, 2)};
        const auto n = seamReport(c);
        if (n.boundaries.size() == 1) {
            EXPECT(why(n.boundaries[0], "seam.pitch_jump") == "no_melody_after", "no_melody_after, got '" + why(n.boundaries[0], "seam.pitch_jump") + "'");
            EXPECT(why(n.boundaries[0], "seam.harmonic_continuity") == "no_harmony_after", "no_harmony_after");
            EXPECT(n.boundaries[0].values.count("seam.closing_long_note"), "no_melody_after: closing long note still defined");
        } else {
            fail("no_melody_after: one boundary");
        }
        checkComplete(n, "no melody after");
    }
    // silent_both and no_harmony_before: bars 2 and 3 are silent
    {
        Composition c;
        c.timeMap = TimeMap(480);
        Track lead = makeTrack(c, "Lead", TrackRole::Lead, 0);
        addNote(lead, c, 0, 1920, 72);
        addNote(lead, c, 5760, 1920, 76);
        c.tracks.push_back(lead);
        c.sections = {section("A", 0, 2), section("B", 2, 2)};
        const auto n = seamReport(c);
        if (n.boundaries.size() == 1) {
            EXPECT(why(n.boundaries[0], "seam.density_step") == "silent_both", "silent_both");
            EXPECT(why(n.boundaries[0], "seam.harmonic_continuity") == "no_harmony_before", "no_harmony_before");
            EXPECT(near(val(n.boundaries[0], "seam.pitch_jump"), 4), "silent bars: pitch jump C5 -> E5 = 4");
        } else {
            fail("silent_both: one boundary");
        }
    }
    // tie-breaks: P and R start at bar 1, X and Y at bar 3: one boundary, before P (first declared), after X
    {
        Composition c = ex;
        c.sections = {section("P", 0, 2), section("R", 0, 2), section("X", 2, 2), section("Y", 2, 2)};
        const auto t = seamReport(c);
        EXPECT(t.boundaries.size() == 1 && t.boundaries[0].sectionBefore == "P" && t.boundaries[0].sectionAfter == "X",
               "tie-breaks: one boundary, before P, after X");
    }
    // (l) scored notes: a humanised copy keeps the identity and changes the note list
    {
        Composition h = multi;
        for (auto& tr : h.tracks)
            for (std::size_t i = 0; i < tr.notes.size(); ++i) {
                auto& n = tr.notes[i];
                n.start += Tick(i % 3) * 5;  // never reorders: onsets are at least a quarter apart within a voice
                n.duration = n.duration * 9 / 10;
                n.velocity = 70;
            }
        const auto hr = seamReport(h);
        EXPECT(hr.scoredTracks.size() == 3 && mr.scoredTracks.size() == 3, "scored notes: three tracks");
        for (std::size_t i = 0; i < std::min(hr.scoredTracks.size(), mr.scoredTracks.size()); ++i) {
            EXPECT(hr.scoredTracks[i].identitySha256 == mr.scoredTracks[i].identitySha256, "scored notes: identity kept, track " + std::to_string(i));
            EXPECT(hr.scoredTracks[i].notesSha256 != mr.scoredTracks[i].notesSha256, "scored notes: note list changed, track " + std::to_string(i));
        }
        EXPECT(hr.scoredIdentitySha256 == mr.scoredIdentitySha256 && hr.scoredNotesSha256 != mr.scoredNotesSha256, "scored notes: song hashes");
        const Json j = seamReportToJson(mr);
        EXPECT(j["scored_notes"]["identity_sha256"].asString().size() == 64 && j["cadence_theory"].asString() == "v1",
               "report JSON carries scored_notes and cadence_theory v1");
    }
    // (m) behaviour freeze over the hand-built fixtures
    {
        Composition cap = ex;
        for (auto& n : cap.tracks[0].notes)
            if (n.pitch == 81) n.pitch = 96;
        const std::string got = fixtureReportsSha({ex, multi, cap});
        auto text = readText(argv[2]);
        std::string want;
        if (text) {
            auto fj = Json::parse(text.value());
            const Json root = fj ? fj.value() : Json();
            if (root["deviations"].isArray()) {
                for (const auto& d : root["deviations"].asArray())
                    if (d.contains("fixture_reports_sha256")) want = d["fixture_reports_sha256"].asString();
            }
        }
        EXPECT(!want.empty(), "freeze record has fixture_reports_sha256");
        EXPECT(got == want, "fixture report sha256 " + got + " differs from the frozen " + want +
                                " (a change to the measure or its checker needs a deviation entry)");
        std::printf("fixture reports sha256 %s\n", got.c_str());
    }
    if (failures) {
        std::printf("r6_seam_metrics_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("MG-885: %zu of %zu songs diagnostic_unquantised under the v1 guard, 0 under the v2 guard\n", v1Unquantised,
                songs.size());
    std::printf("r6_seam_metrics_check: OK (%zu songs, %zu boundaries)\n", songs.size(), total);
    return 0;
}
