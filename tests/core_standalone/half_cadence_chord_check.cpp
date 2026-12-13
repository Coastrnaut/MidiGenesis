// MG-2037 backlog.cap_0455.ac01_choose_half_cadence_note_bar_chord: with cadenceOnChord the half-cadence note of a
// phrase pair is a tone of the chord of its bar.
//   1. C major, antecedent-consequent, 2 bars each; bar 2 (where the half cadence lands) under F major (F A C): the
//      fixed ending G is not a chord tone, so the ending becomes F (degree 3, the nearest, ties down), firstEndMoved;
//      under G major (V) the G ending stays and is not moved; seeds 1..5;
//   2. call-response (fixed ending E, degree 2) under G major: the ending moves to the nearest scale degree that is a
//      tone of G (D, degree 1, ties down);
//   3. without the option the notes equal the old call (the stored output), whatever the chord;
//   4. no chord map: nothing moves.
// Lead 2026-12-13: firstEndReason says "moved", "already a chord tone", "no chord under it" or "off".
// Written and compiled; run in the owner's final test run (2026-12-12 direction). Usage: half_cadence_chord_check.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <vector>

#include "midigenesis/generators/generators.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::gen;

namespace {
ChordEvent chord(Tick start, Tick dur, int root, std::vector<int> pcs) {
    ChordEvent c;
    c.start = start;
    c.duration = dur;
    c.root = root;
    c.pitchClasses = std::move(pcs);
    return c;
}
Context ctxWith(std::vector<int> bar2Chord) {
    Context ctx;
    ctx.key = KeySignature{0, "major"};
    ctx.chords = {chord(0, 1920, 0, {0, 4, 7}), chord(1920, 1920, bar2Chord.front(), bar2Chord), chord(3840, 3840, 0, {0, 4, 7})};
    return ctx;
}
bool inChord(const Context& ctx, const Note& n) {
    const ChordEvent* ch = ctx.chordAt(n.start);
    return ch && std::find(ch->pitchClasses.begin(), ch->pitchClasses.end(), ((n.pitch % 12) + 12) % 12) != ch->pitchClasses.end();
}
}  // namespace

MG_TEST_MAIN(half_cadence_chord_check) {
    const Context underF = ctxWith({5, 9, 0}), underG = ctxWith({7, 11, 2});
    for (int seed = 1; seed <= 5; ++seed) {
        RandomStream mr(static_cast<std::uint64_t>(seed));
        const Motif m = makeMotif(mr, 4, 480);
        // 1. antecedent-consequent
        RandomStream r1(static_cast<std::uint64_t>(seed) + 100), r2(static_cast<std::uint64_t>(seed) + 100);
        auto onF = generatePhrasePair(PhrasePair::AntecedentConsequent, m, 0, 2, underF, 60, r1, PhrasePairOptions{true});
        CHECK(onF.ok() && !onF.value().first.empty());
        const Note& endF = onF.value().first.back();
        CHECK(endF.start >= 1920 && endF.start < 3840);
        CHECK(inChord(underF, endF));
        CHECK(endF.pitch % 12 == 5);  // F, the nearest chord tone below G
        CHECK(onF.value().firstEndMoved && onF.value().firstEndDegree == 3 && onF.value().firstEndReason == "moved");
        auto onG = generatePhrasePair(PhrasePair::AntecedentConsequent, m, 0, 2, underG, 60, r2, PhrasePairOptions{true});
        CHECK(onG.ok() && !onG.value().firstEndMoved && onG.value().firstEndDegree == 4 && onG.value().first.back().pitch % 12 == 7);
        CHECK(onG.value().firstEndReason == "already a chord tone");
        // 2. call-response under G
        RandomStream r3(static_cast<std::uint64_t>(seed) + 100);
        auto cr = generatePhrasePair(PhrasePair::CallResponse, m, 0, 2, underG, 60, r3, PhrasePairOptions{true});
        CHECK(cr.ok() && inChord(underG, cr.value().first.back()) && cr.value().firstEndMoved);
        CHECK(cr.value().firstEndDegree == 1);
        // 3. option off equals the old call
        for (PhrasePair t : {PhrasePair::AntecedentConsequent, PhrasePair::CallResponse, PhrasePair::QuestionAnswer}) {
            RandomStream a(static_cast<std::uint64_t>(seed) + 7), b(static_cast<std::uint64_t>(seed) + 7);
            auto oldCall = generatePhrasePair(t, m, 0, 2, underF, 60, a);
            auto off = generatePhrasePair(t, m, 0, 2, underF, 60, b, PhrasePairOptions{});
            CHECK(oldCall.ok() && off.ok() && oldCall.value().first.size() == off.value().first.size() && !off.value().firstEndMoved);
            CHECK(off.value().firstEndReason == "off");
            for (std::size_t i = 0; i < off.value().first.size(); ++i) CHECK(oldCall.value().first[i].pitch == off.value().first[i].pitch);
            CHECK(oldCall.value().firstEndDegree == off.value().firstEndDegree);
        }
        // 4. no chord map
        Context bare;
        bare.key = KeySignature{0, "major"};
        RandomStream r4(static_cast<std::uint64_t>(seed) + 100);
        auto nc = generatePhrasePair(PhrasePair::AntecedentConsequent, m, 0, 2, bare, 60, r4, PhrasePairOptions{true});
        CHECK(nc.ok() && !nc.value().firstEndMoved && nc.value().firstEndDegree == 4 && nc.value().firstEndReason == "no chord under it");
    }
    std::printf("half_cadence_chord_check: OK\n");
    return 0;
}
