// MG-1420 core.analysis.boundary_cadence_labels and the punch joins (specs/1420-mg-1420-album-musician-present-part-1-of-2).
// Cases:
//   labels  five constructed songs (4/4, 480 ticks a beat, block chords of one piano part): a modulating song (PAC in C,
//           HC in F approached by V of V, PC in C), a song whose sections start after a beat of rest with a V of V half cadence in C, a song with a
//           section held on one chord, an A minor song and a song without sections. The labels and bars of the first
//           song; fewer unknowns than the MG-756 seam cadence over the compared boundaries; a planted all-unknown
//           reading rejected; byte-identical JSON.
//   joins   both joins and both sides, chords read by their top pitch, an empty scope undefined (not 0), a scope at the
//           song start (no outside neighbour), an invalid scope.
// Usage: boundary_cadence_check labels|joins
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/boundary_cadence.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

constexpr Tick kBeat = 480;

void chord(Track& t, int beat, int beats, const std::vector<int>& pitches) {
    for (int p : pitches) {
        Note n;
        n.start = beat * kBeat;
        n.duration = beats * kBeat;
        n.pitch = p;
        t.notes.push_back(n);
    }
}

const std::vector<int> C = {48, 60, 64, 67, 72};
const std::vector<int> G = {43, 59, 62, 67, 74};
const std::vector<int> G7 = {43, 59, 62, 65, 67, 74};
const std::vector<int> F = {41, 60, 65, 69, 77};
const std::vector<int> Am = {45, 60, 64, 69, 72};
const std::vector<int> Dm = {50, 62, 65, 69, 74};
const std::vector<int> E = {40, 59, 64, 68, 71};
const std::vector<int> D = {50, 62, 66, 69, 74};
const std::vector<int> AmTop = {45, 60, 64, 69, 81};

Section sec(const char* label, int startBar, int bars) {
    Section s;
    s.label = label;
    s.type = "custom";
    s.startBar = startBar;
    s.bars = bars;
    return s;
}

KeySignature key(int tonic, const char* scale = "major") {
    KeySignature k;
    k.tonic = tonic;
    k.scale = scale;
    return k;
}

// Two-bar section from `bar`: `first` (from beat `lead`, after `lead` beats of rest), then `pen` and `fin` two beats each.
void cadence(Track& t, int bar, const std::vector<int>& first, const std::vector<int>& pen, const std::vector<int>& fin, int lead = 0) {
    chord(t, bar * 4 + lead, 4 - lead, first);
    chord(t, bar * 4 + 4, 2, pen);
    chord(t, bar * 4 + 6, 2, fin);
}

Composition base(const KeySignature& k) {
    Composition c;
    c.key = k;
    Track t;
    t.id = 7;
    t.name = "piano";
    c.tracks.push_back(t);
    return c;
}

std::vector<Composition> fixtureSet() {
    std::vector<Composition> set;
    {  // 1. modulating
        Composition c = base(key(0));
        c.keyChanges = {{2, key(5)}, {4, key(0)}};
        cadence(c.tracks[0], 0, C, G, C);
        cadence(c.tracks[0], 2, F, G, C);
        cadence(c.tracks[0], 4, C, F, C);
        c.sections = {sec("A", 0, 2), sec("B", 2, 2), sec("C", 4, 2)};
        set.push_back(c);
    }
    {  // 2. sections start after a beat of rest; B closes on a half cadence approached by V of V (D major)
        Composition c = base(key(0));
        cadence(c.tracks[0], 0, C, G7, C);
        cadence(c.tracks[0], 2, F, D, G, 1);
        cadence(c.tracks[0], 4, Am, F, C, 1);
        c.sections = {sec("A", 0, 2), sec("B", 2, 2), sec("C", 4, 2)};
        set.push_back(c);
    }
    {  // 3. a section held on one chord
        Composition c = base(key(0));
        chord(c.tracks[0], 0, 8, C);
        cadence(c.tracks[0], 2, F, G, C, 1);
        c.sections = {sec("held", 0, 2), sec("close", 2, 2)};
        set.push_back(c);
    }
    {  // 4. A minor
        Composition c = base(key(9, "minor"));
        cadence(c.tracks[0], 0, Am, E, AmTop);
        cadence(c.tracks[0], 2, Dm, Am, E, 1);
        cadence(c.tracks[0], 4, Am, E, AmTop, 1);
        c.sections = {sec("A", 0, 2), sec("B", 2, 2), sec("C", 4, 2)};
        set.push_back(c);
    }
    {  // 5. no sections
        Composition c = base(key(0));
        cadence(c.tracks[0], 0, C, G, C);
        set.push_back(c);
    }
    return set;
}

int labels() {
    const auto set = fixtureSet();
    const BoundaryCadenceReport m = boundaryCadenceLabels(set[0]);
    CHECK(m.labels.size() == 3);
    CHECK(m.labels[0].bar == 3 && m.labels[0].label == "closing" && m.labels[0].subtype == "PAC" && m.labels[0].key == "C major");
    CHECK(m.labels[1].bar == 5 && m.labels[1].label == "closing" && m.labels[1].subtype == "HC" && m.labels[1].key == "F major");
    CHECK(m.labels[2].bar == 7 && m.labels[2].label == "open" && m.labels[2].subtype == "PC" && m.labels[2].songEnd);
    CHECK(boundaryCadenceLabels(set[4]).labels.empty());

    int today = 0, now = 0, compared = 0, plantedUnknown = 0;
    for (const auto& song : set) {
        const auto r = boundaryCadenceLabels(song);
        today += r.todayUnknown;
        now += r.newUnknown;
        compared += r.compared;
        for (const auto& l : r.labels)
            if (l.compared) ++plantedUnknown;  // the planted reading leaves every compared boundary unknown
        std::printf("song %s: compared %d, today unknown %d, new unknown %d\n", song.sections.empty() ? "-" : song.sections[0].label.c_str(),
                    r.compared, r.todayUnknown, r.newUnknown);
    }
    std::printf("fixture set: compared %d, today unknown %d, new unknown %d\n", compared, today, now);
    CHECK(compared > 0);
    CHECK(now < today);
    CHECK(!(plantedUnknown < today));  // the planted all-unknown reading fails the same test

    // The held section is unknown with its reason; the minor song closes and opens as expected.
    const auto held = boundaryCadenceLabels(set[2]);
    CHECK(held.labels[0].label == "unknown" && held.labels[0].reason == "no_change");
    const auto minor = boundaryCadenceLabels(set[3]);
    CHECK(minor.labels[0].subtype == "PAC" && minor.labels[1].subtype == "HC" && minor.labels[0].key == "A minor");

    const std::string j = boundaryCadenceJson(m).dump();
    CHECK(j == boundaryCadenceJson(boundaryCadenceLabels(set[0])).dump());
    CHECK(j.find("\"schema\":\"mg.boundary_cadence/1\"") != std::string::npos);
    return 0;
}

int joins() {
    Track t;
    t.name = "lead";
    auto note = [&](Tick start, int pitch) {
        Note n;
        n.start = start;
        n.duration = kBeat;
        n.pitch = pitch;
        t.notes.push_back(n);
    };
    note(0, 60);
    note(480, 64);   // last outside note before the scope: E4
    note(960, 67);   // first inside: G4 (with a lower chord tone)
    note(960, 55);
    note(1440, 72);  // last inside: C5
    note(1920, 69);  // first after the scope: A4
    const auto r = punchJoins(t, 960, 1920);
    CHECK(r.valid);
    CHECK(r.in.outside == 64 && r.in.inside == 67 && r.in.leap == 3);
    CHECK(r.out.inside == 72 && r.out.outside == 69 && r.out.leap == -3);
    const std::string text = punchJoinText(r);
    CHECK(text.find("In join: outside E4 (64), inside G4 (67), leap +3") != std::string::npos);
    CHECK(text.find("Out join: inside C5 (72), outside A4 (69), leap -3") != std::string::npos);

    // Empty scope: both leaps undefined, never 0.
    const auto empty = punchJoins(t, 2400, 2880);
    CHECK(!empty.in.leap && !empty.out.leap && empty.in.reason == "empty_scope" && empty.out.reason == "empty_scope");
    const std::string et = punchJoinText(empty);
    CHECK(et.find("leap undefined (empty scope)") != std::string::npos && et.find("leap 0") == std::string::npos);

    // Scope at the song start: in join has no neighbour; the out join is shown.
    const auto start = punchJoins(t, 0, 960);
    CHECK(!start.in.leap && start.in.reason == "no_neighbour" && start.out.leap == 3);
    CHECK(punchJoinText(start).find("Out join:") != std::string::npos);

    CHECK(!punchJoins(t, 960, 960).valid && punchJoinText(punchJoins(t, 960, 960)) == "No scope.");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(boundary_cadence_check, int argc, char** argv) {
    const std::string what = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (what == "labels") rc = labels();
    else if (what == "joins") rc = joins();
    if (rc == 0) std::printf("boundary_cadence_check %s: OK\n", what.c_str());
    return rc;
}
