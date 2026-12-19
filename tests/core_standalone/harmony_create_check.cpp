// MG-2035 (evaluation: harmony, system: create). Qt-free. Cases:
//   local_key   - a C song with a G section closing D7-G is read in G (local_estimate) and reports PAC there, where the
//                 whole-song reading (MG-1985, unchanged) does not; a covering key change wins; an empty section falls
//                 back; a song without sections is read in 8-bar windows.
//   three_voice - a three-voice track is split and every voice pair is reviewed: parallel fifths placed in each pair
//                 are reported once with that pair; a four-note chord track keeps cp.texture.
//   voicing     - close, open, drop2, drop3 and spread give five different note sets on a triad, in the harmony
//                 realisation and in the compiler voicing step; four-voice drop3 is unchanged; no no-effect warning.
#include "mg_test_main.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/analysis/section_cadence.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/harmony.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/timeline.h"
#include "midigenesis/orchestration/counterpoint_specialist.h"
#include "midigenesis/orchestration/state.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d) [%s]\n", #x, __FILE__, __LINE__, label); return 1; } } while (0)

namespace {
using namespace mg;
namespace mgl = mg::mgl;
namespace orch = mg::orch;

// ---- local_key ----
void chordAt(Track& t, StableId& id, Tick start, Tick len, std::vector<int> pitches) {
    for (int p : pitches) {
        Note n;
        n.id = id++;
        n.start = start;
        n.duration = len;
        n.pitch = p;
        t.notes.push_back(n);
    }
}

Composition modulating(bool withSections) {
    Composition c;
    c.title = "local key";
    c.key = KeySignature{0, "major"};
    c.keyDeclared = true;
    const Tick bar = c.timeMap.ticksPerBar(0), half = bar / 2;
    Track t;
    t.id = 1;
    t.name = "PNO";
    t.role = TrackRole::Piano;
    StableId id = 100;
    // Section A (bars 0-3) in C: C F G7 C.
    chordAt(t, id, 0 * bar, bar, {48, 60, 64, 67});
    chordAt(t, id, 1 * bar, bar, {53, 60, 65, 69});
    chordAt(t, id, 2 * bar, bar, {55, 59, 62, 65});
    chordAt(t, id, 3 * bar, bar, {48, 60, 64, 67});
    // Section B (bars 4-7) in G: G C D7 | D7 G (G on top).
    chordAt(t, id, 4 * bar, bar, {43, 59, 62, 67});
    chordAt(t, id, 5 * bar, bar, {48, 60, 64, 67});
    chordAt(t, id, 6 * bar, bar, {50, 54, 60, 66});
    chordAt(t, id, 7 * bar, half, {50, 54, 57, 60});
    chordAt(t, id, 7 * bar + half, half, {43, 59, 62, 67});
    c.tracks.push_back(t);
    if (withSections) {
        c.sections.push_back(Section{"A", "verse", 0, 4});
        c.sections.push_back(Section{"B", "chorus", 4, 4});
        c.sections.push_back(Section{"C", "outro", 8, 2});  // silent: no notes, no local key
    }
    return c;
}

int localKey() {
    const char* label = "local_key";
    const Composition c = modulating(true);
    const auto local = analysis::sectionCadencesLocalKey(c);
    CHECK(local.sections.size() == 3);
    const auto& b = local.sections[1];
    CHECK(b.keySource == "local_estimate" && b.key.tonic == 7 && b.key.scale == "major");
    CHECK(b.subtype == "PAC");
    const auto& a = local.sections[0];
    CHECK(a.keySource == "local_estimate" && a.key.tonic == 0 && a.key.scale == "major");
    CHECK(local.sections[2].keySource == "declared" && local.sections[2].key.tonic == 0);  // fallback
    // The whole-song reading (MG-1985) is unchanged and misses the G cadence.
    const auto global = analysis::sectionCadences(c);
    CHECK(global.sections.size() == 3 && global.sections[1].keySource == "declared" && global.sections[1].key.tonic == 0);
    CHECK(global.sections[1].subtype != "PAC");
    // A declared key change covering the section wins over the local estimate.
    Composition changed = c;
    changed.keyChanges.push_back(KeyChange{4, KeySignature{2, "major"}});
    const auto withChange = analysis::sectionCadencesLocalKey(changed);
    CHECK(withChange.sections[1].keySource == "key_change" && withChange.sections[1].key.tonic == 2);
    // No sections: 8-bar windows from bar 0, the last one shorter.
    Composition bare = modulating(false);
    StableId id = 900;
    chordAt(bare.tracks[0], id, 8 * bare.timeMap.ticksPerBar(0), 4 * bare.timeMap.ticksPerBar(0), {48, 60, 64, 67});
    const auto windows = analysis::sectionCadencesLocalKey(bare);
    CHECK(windows.sections.size() == 2);
    CHECK(windows.sections[0].label == "window 1" && windows.sections[0].firstBar == 0 && windows.sections[0].lastBar == 7);
    CHECK(windows.sections[1].label == "window 2" && windows.sections[1].firstBar == 8 && windows.sections[1].lastBar == 11);
    return 0;
}

// ---- three_voice ----
mgl::Project projectFrom(const std::string& text) {
    mgl::Project p;
    auto r = mgl::parseText(text);
    if (!r.ok()) return p;
    p.plan = *r.document;
    auto c = mgl::compile(p.plan);
    if (c.ok()) p.score = *c.composition;
    return p;
}

void put(mgl::Project& p, const std::string& track, Tick start, int pitch, Tick dur) {
    for (auto& t : p.score.tracks)
        if (t.name == track) {
            Note n;
            n.id = p.score.allocateId();
            n.start = start;
            n.duration = dur;
            n.pitch = pitch;
            t.notes.push_back(n);
            t.sortEvents();
        }
}

const char* kVoices = "MGL 1\nPPQ 96\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nTRACK CH { ROLE pad }\n";

// Two whole-note chords (bars 1 and 2) of upper, middle and lower pitches.
orch::CpReview review(std::vector<int> first, std::vector<int> second) {
    auto p = projectFrom(kVoices);
    for (int pitch : first) put(p, "CH", 0, pitch, 384);
    for (int pitch : second) put(p, "CH", 384, pitch, 384);
    return orch::analyseCounterpoint(orch::buildSnapshot(p, {}, 1, 0));
}

int parallels(const orch::CpReview& r, const std::string& pair) {
    int n = 0;
    for (const auto& f : r.findings) n += f.code == "cp.parallel_perfect" && f.pair == pair ? 1 : 0;
    return n;
}

int threeVoice() {
    const char* label = "three_voice";
    const std::string um = "CH:upper/CH:middle", ml = "CH:middle/CH:lower", ul = "CH:upper/CH:lower";
    // Fifths only between middle and lower: E5 G4 C4 -> F5 A4 D4.
    const auto a = review({76, 67, 60}, {77, 69, 62});
    CHECK(a.error.empty() && a.pairs.size() == 3);
    CHECK(a.pairs[0].id == um && a.pairs[1].id == ml && a.pairs[2].id == ul && a.pairs[0].split);
    CHECK(parallels(a, ml) == 1 && parallels(a, um) == 0 && parallels(a, ul) == 0);
    // Fifths only between upper and lower: G4 E4 C4 -> A4 F4 D4.
    const auto b = review({67, 64, 60}, {69, 65, 62});
    CHECK(parallels(b, ul) == 1 && parallels(b, um) == 0 && parallels(b, ml) == 0);
    // Fifths only between upper and middle: D5 G4 C4 -> E5 A4 C4 (lower holds its pitch).
    const auto c = review({74, 67, 60}, {76, 69, 60});
    CHECK(parallels(c, um) == 1 && parallels(c, ml) == 0 && parallels(c, ul) == 0);
    // Four notes at once: the texture finding, no pairs.
    auto p = projectFrom(kVoices);
    for (int pitch : {60, 64, 67, 71}) put(p, "CH", 0, pitch, 384);
    orch::CpOptions o;
    o.tracks = {"CH"};
    const auto four = orch::analyseCounterpoint(orch::buildSnapshot(p, {}, 1, 0), o);
    bool texture = false;
    for (const auto& f : four.findings) texture = texture || f.code == "cp.texture";
    CHECK(texture && four.pairs.empty());
    return 0;
}

// ---- voicing ----
std::vector<int> realized(const std::string& chord, const std::string& voicing) {
    auto doc = mgl::parseText("MGL 1\nHARMONY { " + chord + " ; VOICING " + voicing + " }\n");
    if (!doc.ok()) return {};
    auto tl = mgl::buildTimeline(*doc.document);
    if (!tl.ok()) return {};
    auto r = mgl::realizeHarmony(*doc.document, *tl.timeline);
    return r.ok() && r.spans.size() == 1 ? r.spans[0].voicing : std::vector<int>{};
}

std::vector<int> shaped(const std::string& voicing, std::size_t* count) {
    std::vector<Note> notes;
    StableId id = 1;
    for (int p : {67, 64, 60}) {
        Note n;
        n.id = id++;
        n.start = 0;
        n.duration = 480;
        n.pitch = p;
        notes.push_back(n);
    }
    *count = mgl::applyVoicing(notes, voicing, 0, 127);
    std::vector<int> out;
    for (const auto& n : notes) out.push_back(n.pitch);
    std::sort(out.begin(), out.end());
    return out;
}

std::vector<int> compiledPad(const std::string& voicing, bool* noEffect) {
    const std::string plan = "MGL 1\nKEY C_MAJOR\nTEMPO 120\nMETER 4/4\nSECTION A 4 BARS { HARMONY h }\nHARMONY h { C | F | G | C ; VOICING " + voicing +
                             " }\nTRACK PAD { ROLE pad; ENGINE pad_voice_led; FOLLOW HARMONY h }\n";
    auto doc = mgl::parseText(plan);
    if (!doc.ok()) return {};
    auto c = mgl::compile(*doc.document);
    *noEffect = false;
    for (const auto& d : c.diagnostics) *noEffect = *noEffect || d.code == "mgl.compile.no_effect";
    std::vector<int> out;
    if (!c.ok()) return out;
    for (const auto& t : c.composition->tracks)
        for (const auto& n : t.notes) out.push_back(n.pitch);
    return out;
}

int voicing() {
    const char* label = "voicing";
    const std::vector<std::string> modes = {"CLOSE", "OPEN", "DROP2", "DROP3", "SPREAD"};
    std::set<std::vector<int>> harmonySets, shapedSets;
    for (const auto& m : modes) {
        const auto v = realized("C", m);
        CHECK(v.size() == 3);
        harmonySets.insert(v);
        std::size_t count = 0;
        std::string lower = m;
        for (auto& ch : lower) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        const auto s = shaped(lower, &count);
        CHECK(s.size() == 3);
        shapedSets.insert(s);
    }
    CHECK(harmonySets.size() == 5 && shapedSets.size() == 5);
    CHECK(realized("C", "DROP3") == (std::vector<int>{48, 52, 67}));                 // drop 2 and 3
    CHECK(realized("Cmaj7", "DROP3") == (std::vector<int>{52, 60, 67, 71}));         // four voices unchanged
    std::size_t count = 0;
    CHECK(shaped("drop3", &count) == (std::vector<int>{48, 52, 67}) && count == 1);  // the chord was shaped
    bool noEffect3 = true, noEffect2 = true;
    const auto d3 = compiledPad("DROP3", &noEffect3);
    const auto d2 = compiledPad("DROP2", &noEffect2);
    CHECK(!d3.empty() && !noEffect3 && !noEffect2);
    CHECK(d3 != d2);  // a plan with DROP3 on triads sounds different from DROP2
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(harmony_create_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    int rc = 0;
    if (which.empty() || which == "local_key") rc = rc ? rc : localKey();
    if (which.empty() || which == "three_voice") rc = rc ? rc : threeVoice();
    if (which.empty() || which == "voicing") rc = rc ? rc : voicing();
    if (rc) return rc;
    std::printf("harmony_create_check: OK\n");
    return 0;
}
