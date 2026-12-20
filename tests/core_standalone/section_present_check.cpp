// MG-2034: section evaluation details shown in full. Qt-free. Cases:
//   contrast  - segmentation source and pair contributions; the pair mean equals song.section_contrast
//   fit       - excluded and tied sections; the minimum equals song.melody_fit_section_min
//   contract  - every artifact kind declares a contract; a note-equal MIDI with other bytes repeats, a changed note does not
//   threshold - 0.0496 against 0.05 is printed beside the threshold, never as 0.05
#include "mg_test_main.h"
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/artifact_contract.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/section_report.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d) [%s]\n", #x, __FILE__, __LINE__, label); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::analysis;

void add(Track& t, StableId& id, Tick start, Tick len, int pitch, int velocity = 90) {
    Note n;
    n.id = id++;
    n.start = start;
    n.duration = len;
    n.pitch = pitch;
    n.velocity = velocity;
    t.notes.push_back(n);
}

Track track(int id, const char* name, TrackRole role, int channel) {
    Track t;
    t.id = static_cast<StableId>(id);
    t.name = name;
    t.role = role;
    t.channel = channel;
    return t;
}

// bars x (notes per bar) on a lead, a bass from `bassFrom`, pitch offset per section.
Composition song(int bars, bool sections) {
    Composition c;
    c.title = "present";
    const Tick bar = c.timeMap.ticksPerBar(0), q = bar / 4;
    Track lead = track(1, "LEAD", TrackRole::Lead, 0), bass = track(2, "BASS", TrackRole::Bass, 1);
    StableId id = 100;
    for (int b = 0; b < bars; ++b) {
        const int per = b < 8 ? 4 : b < 16 ? 2 : 1;
        const int base = b < 8 ? 72 : b < 16 ? 60 : 67;
        for (int k = 0; k < per; ++k) add(lead, id, b * bar + k * (bar / per), bar / per, base + (k % 2) * 4);
        if (b >= 8) add(bass, id, b * bar, bar, 36);
        (void)q;
    }
    c.tracks = {lead, bass};
    if (sections) c.sections = {Section{"A", "verse", 0, 8}, Section{"B", "chorus", 8, 8}, Section{"C", "outro", 16, 8}};
    return c;
}

const MetricValue* metric(const std::vector<MetricValue>& v, const std::string& id) {
    for (const auto& m : v)
        if (m.id == id) return &m;
    return nullptr;
}

int contrast() {
    const char* label = "contrast";
    for (const bool declared : {true, false}) {
        const Composition c = song(24, declared);
        const auto r = sectionContrastReport(c);
        CHECK(r.source == (declared ? "declared" : "fallback_8_bar_blocks"));
        CHECK(r.segments.size() == 3 && r.pairs.size() == 2 && r.value);
        CHECK(r.pairs[0].registerShift && r.pairs[0].density > 0 && r.pairs[0].parts > 0);  // B adds the bass
        const auto descriptors = computeSongDescriptors(c);  // keep the vector alive: m points into it
        const auto* m = metric(descriptors, "song.section_contrast");
        CHECK(m && !m->unknown && std::fabs(m->raw - *r.value) < 1e-12);
        const Json j = sectionContrastReportJson(r);
        CHECK(j["source"].asString() == r.source && j["pairs"].asArray().size() == 2);
    }
    const auto none = sectionContrastReport(song(6, false));
    CHECK(none.source == "none" && !none.value && !none.reason.empty() && none.pairs.empty());
    return 0;
}

int fit() {
    const char* label = "fit";
    Composition c;
    c.title = "fit";
    const Tick bar = c.timeMap.ticksPerBar(0), half = bar / 2;
    Track lead = track(1, "LEAD", TrackRole::Lead, 0);
    StableId id = 100;
    // A (bars 0-1): 4 strong beats, 2 on C chord tones (C, E), 2 off (D, F) -> 0.5
    // B (bars 2-3): 4 strong beats, 2 on, 2 off -> 0.5 (tied with A)
    // C (bars 4-5): 2 strong beats only -> excluded
    // D (bars 6-7): 4 strong beats all on -> 1.0
    const int a[] = {60, 62, 64, 65}, d[] = {60, 64, 67, 72};
    for (int i = 0; i < 4; ++i) add(lead, id, (i / 2) * bar + (i % 2) * half, half, a[i]);
    for (int i = 0; i < 4; ++i) add(lead, id, 2 * bar + (i / 2) * bar + (i % 2) * half, half, a[i]);
    add(lead, id, 4 * bar, bar, 60);
    add(lead, id, 5 * bar, bar, 62);
    for (int i = 0; i < 4; ++i) add(lead, id, 6 * bar + (i / 2) * bar + (i % 2) * half, half, d[i]);
    c.tracks = {lead};
    ChordEvent cmaj;
    cmaj.start = 0;
    cmaj.duration = 8 * bar;
    cmaj.root = 0;
    cmaj.pitchClasses = {0, 4, 7};
    c.chords = {cmaj};
    c.sections = {Section{"A", "verse", 0, 2}, Section{"B", "verse", 2, 2}, Section{"C", "bridge", 4, 2}, Section{"D", "chorus", 6, 2}};
    const auto r = sectionFitReport(c);
    CHECK(r.sections.size() == 4 && r.minimum && std::fabs(*r.minimum - 0.5) < 1e-12);
    CHECK(r.sections[2].excluded && r.sections[2].strong == 2 && !r.sections[2].share);
    CHECK(r.tied == (std::vector<std::string>{"A", "B"}));
    const auto descriptors = computeSongDescriptors(c);  // keep the vector alive: m points into it
    const auto* m = metric(descriptors, "song.melody_fit_section_min");
    CHECK(m && !m->unknown && std::fabs(m->raw - *r.minimum) < 1e-12);
    const Json j = sectionFitReportJson(r);
    CHECK(j["tied"].asArray().size() == 2 && j["sections"].asArray()[2]["excluded"].asBool());
    Composition bare = c;
    bare.chords.clear();
    CHECK(sectionFitReport(bare).reason == "no chord map");
    return 0;
}

int contract() {
    const char* label = "contract";
    for (const auto& k : artifactContracts()) CHECK(k.contract == "byte_identical" || k.contract == "canonical_notes");
    Composition c = song(8, false);
    const auto bytesA = midi::writeSmf(midi::compositionToSmf(c));
    Composition renamed = c;
    renamed.title = "present, renamed";
    renamed.tracks[0].name = "MELODY";
    const auto bytesB = midi::writeSmf(midi::compositionToSmf(renamed));
    CHECK(bytesA != bytesB);  // byte for byte they differ
    const auto same = compareArtifacts("mid", bytesA, bytesB);
    CHECK(same.repeatable && same.contract == "canonical_notes");
    Composition moved = c;
    moved.tracks[0].notes[3].pitch += 1;
    const auto diff = compareArtifacts("mid", bytesA, midi::writeSmf(midi::compositionToSmf(moved)));
    CHECK(!diff.repeatable && diff.difference.find("notes differ") != std::string::npos);
    std::vector<std::uint8_t> j1 = {'{', '}', '\n'}, j2 = {'{', ' ', '}'};
    const auto json = compareArtifacts("json", j1, j2);
    CHECK(!json.repeatable && json.contract == "byte_identical" && json.difference == "bytes differ at offset 1");
    CHECK(compareArtifacts("json", j1, j1).repeatable);
    const auto unknown = compareArtifacts("wav", j1, j1);
    CHECK(!unknown.repeatable && unknown.contract.empty());
    return 0;
}

int threshold() {
    const char* label = "threshold";
    const auto near = thresholdText(0.0496, 0.05, 2);
    CHECK(near.text == "0.0496 (threshold 0.05, below)" && near.relation == "below" && near.decimals == 4);
    CHECK(near.text.rfind("0.05 ", 0) != 0);  // never printed as 0.05
    CHECK(thresholdText(0.0731, 0.05, 2).text == "0.07 (threshold 0.05, above)");
    CHECK(thresholdText(0.05, 0.05, 2).text == "0.05 (threshold 0.05, at)");
    CHECK(thresholdText(0.0500000001, 0.05, 2).decimals == 6);  // capped
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(section_present_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    int rc = 0;
    if (which.empty() || which == "contrast") rc = rc ? rc : contrast();
    if (which.empty() || which == "fit") rc = rc ? rc : fit();
    if (which.empty() || which == "contract") rc = rc ? rc : contract();
    if (which.empty() || which == "threshold") rc = rc ? rc : threshold();
    if (rc) return rc;
    std::printf("section_present_check: OK\n");
    return 0;
}
