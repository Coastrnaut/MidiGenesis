// MG-756 (R6-014) core.r6_seam_metrics: the seam metrics of the frozen contract
// (docs/lab/engineering/rounds/round6/contracts/seam-metrics.md).
//   (a) the contract's worked example gives its stated values (pitch jump 9, density step 1/6, continuity 0.2, PAC,
//       closing long note 1, closing tonic 1) and the notes_only key is C major; song values equal the boundary values;
//   (b) replacing the declared chord map by IV then ii leaves every value unchanged (realised mode only);
//   (c) one section -> zero boundaries, every song value unknown no_boundary (never 0);
//   (d) no melody before the boundary -> no_melody_before for pitch jump, long note and tonic;
//   (e) percussion only across a boundary -> density defined, pitch jump and continuity unknown;
//   (f) the report carries cadence_scope, cadence_scope_flags and the consumer rule;
//   (g) the 24 R6-004 songs: boundaries = distinct section starts after tick 0, six entries per boundary;
//   (h) byte-identical JSON on a second run;
//   (i) the registry holds the six ids, family seam, descriptors with unchecked cards, after the song family.
// Usage: r6_seam_metrics_check <R6-004 songs dir>
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "../theory/cadence/cadence_support.h"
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
    if (argc < 2) {
        std::printf("usage: r6_seam_metrics_check <R6-004 songs dir>\n");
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
        EXPECT(j["schema"].asString() == "mg.seam_report/1", "schema");
        EXPECT(j.contains("cadence_scope") && j["cadence_scope"].isString() && !j["cadence_scope"].asString().empty(), "cadence_scope present");
        EXPECT(j["cadence_scope_flags"].isArray(), "cadence_scope_flags present");
        EXPECT(j["consumer_rule"].asString().find("never pooled") != std::string::npos, "consumer rule stated");
    }
    // (g) R6-004 songs
    std::vector<std::string> errors;
    const auto songs = cadtest::loadSongs(argv[1], errors);
    for (const auto& e : errors) fail(e);
    std::size_t total = 0;
    for (const auto& s : songs) {
        std::set<Tick> starts;
        for (const auto& sec : s.comp.sections) {
            const Tick t = s.comp.timeMap.barToTick(sec.startBar);
            if (t > 0) starts.insert(t);
        }
        const auto rep = seamReport(s.comp);
        EXPECT(rep.boundaries.size() == starts.size(), s.name + ": boundary count " + std::to_string(rep.boundaries.size()) + " != " + std::to_string(starts.size()));
        EXPECT(!starts.empty(), s.name + ": has boundaries");
        checkComplete(rep, s.name);
        total += rep.boundaries.size();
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
    if (failures) {
        std::printf("r6_seam_metrics_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_seam_metrics_check: OK (%zu songs, %zu boundaries)\n", songs.size(), total);
    return 0;
}
