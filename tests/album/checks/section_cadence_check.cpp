// MG-1985 album.cadence_across_key_change: section-end cadences read in the key in force
// (specs/1985-mg-1985-album-system-measure). A constructed 4/4 song (480 ticks a beat), one piano part of block chords
// (bass, triad, top note), three two-bar sections:
//   A  C major  | C . . . | G G C C |  -> PAC in C major
//   B  F major  | F . . . | G G C C |  -> HC in F major (V of V to V); the whole-song C major reading says PAC (planted
//                                        failure, rejected)
//   C  C major  | C . . . | F F C C |  -> PC in C major
// plus: an F major section ending C7 to F with F on top (PAC in F major), an undeclared key (source estimated), a
// one-chord section (unknown, no_change), a silent section (unknown, silent) and byte-identical JSON on rerun.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/section_cadence.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

constexpr Tick kBeat = 480;

// One chord: pitches sounding together for `beats` beats from `beat`.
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
const std::vector<int> F = {41, 60, 65, 69, 77};
const std::vector<int> C7 = {48, 58, 64, 67, 72};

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

// Two-bar section from `bar`: first bar `first`, then two beats `pen` and two beats `fin`.
void cadence(Track& t, int bar, const std::vector<int>& first, const std::vector<int>& pen, const std::vector<int>& fin) {
    chord(t, bar * 4, 4, first);
    chord(t, bar * 4 + 4, 2, pen);
    chord(t, bar * 4 + 6, 2, fin);
}

Composition modulating() {
    Composition c;
    c.key = key(0);
    c.keyChanges.push_back({2, key(5)});
    c.keyChanges.push_back({4, key(0)});
    Track t;
    t.name = "piano";
    t.role = TrackRole::Other;
    t.channel = 0;
    cadence(t, 0, C, G, C);
    cadence(t, 2, F, G, C);
    cadence(t, 4, C, F, C);
    c.tracks.push_back(t);
    c.sections = {sec("A", 0, 2), sec("B", 2, 2), sec("C", 4, 2)};
    return c;
}

}  // namespace

MG_TEST_MAIN(section_cadence_check) {
    // US1: the three sections in the key in force.
    const Composition song = modulating();
    const SectionCadenceReport r = sectionCadences(song);
    CHECK(r.sections.size() == 3);
    CHECK(r.sections[0].subtype == "PAC" && sectionCadenceKeyName(r.sections[0].key) == "C major" && r.sections[0].keySource == "declared");
    CHECK(r.sections[1].subtype == "HC" && sectionCadenceKeyName(r.sections[1].key) == "F major" && r.sections[1].keySource == "key_change");
    CHECK(r.sections[1].penultimate && r.sections[1].penultimate->root == 7 && r.sections[1].finalChord->root == 0);
    CHECK(r.sections[2].subtype == "PC" && sectionCadenceKeyName(r.sections[2].key) == "C major");
    CHECK(sectionCadenceCloses("HC") && sectionCadenceCloses("PAC") && !sectionCadenceCloses("PC"));

    // US1 scenario 2: the planted whole-song-key reading reads section B as PAC in C major; the check above rejects it.
    const SectionCadenceReport planted = sectionCadencesInKey(song, key(0));
    CHECK(planted.sections[1].subtype == "PAC");
    CHECK(planted.sections[1].subtype != r.sections[1].subtype);

    // SC-003: byte-identical JSON.
    const std::string j1 = sectionCadencesJson(r).dump();
    CHECK(j1 == sectionCadencesJson(sectionCadences(song)).dump());
    CHECK(j1.find("\"schema\":\"mg.section_cadence/1\"") != std::string::npos);

    // US2: C7 to F with F on top in the F major section is PAC in F major.
    {
        Composition c = modulating();
        c.tracks[0].notes.clear();
        cadence(c.tracks[0], 0, C, G, C);
        cadence(c.tracks[0], 2, F, C7, F);
        cadence(c.tracks[0], 4, C, F, C);
        const auto r2 = sectionCadences(c);
        CHECK(r2.sections[1].subtype == "PAC" && sectionCadenceKeyName(r2.sections[1].key) == "F major");
    }

    // Undeclared key: the notes-only estimate is the key (source estimated); a C major song reads PAC at its end.
    {
        Composition c;
        c.keyDeclared = false;
        Track t;
        t.name = "piano";
        cadence(t, 0, C, G, C);
        cadence(t, 2, F, G, C);
        c.tracks.push_back(t);
        c.sections = {sec("A", 0, 2), sec("B", 2, 2)};
        const auto r3 = sectionCadences(c);
        CHECK(r3.sections.size() == 2 && r3.sections[0].keySource == "estimated");
        CHECK(sectionCadenceKeyName(r3.sections[0].key) == "C major" && r3.sections[0].subtype == "PAC");
    }

    // One chord for the whole section, a silent section and a modal key: unknown with their reasons.
    {
        Composition c;
        c.key = key(0);
        Track t;
        t.name = "piano";
        chord(t, 0, 8, C);
        c.tracks.push_back(t);
        c.sections = {sec("held", 0, 2), sec("rest", 2, 2), sec("empty", 4, 0)};
        auto r4 = sectionCadences(c);
        CHECK(r4.sections.size() == 2);
        CHECK(r4.sections[0].subtype == "unknown" && r4.sections[0].reason == "no_change");
        CHECK(r4.sections[1].subtype == "unknown" && r4.sections[1].reason == "silent");
        c.key = key(2, "dorian");
        r4 = sectionCadences(c);
        CHECK(r4.sections[0].subtype == "unknown" && r4.sections[0].reason == "no_key");
    }

    std::printf("section_cadence_check: OK\n");
    return 0;
}
