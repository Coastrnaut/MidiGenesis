// MG-1543 backlog.cap_0181.ac04_independent_bass_differs_in_pitch_only: an independent bass line and the plain root line
// have the same rhythm and differ only in pitch, including anticipations
// (specs/1543-mg-1543-generation-engines-musician-create-part-2-of-2).
// On four bars of the D minor catalogue fixture (i-VI-III-VII, one chord per bar), bass register 31-55:
//   1. a root line with quarter notes and an anticipation (an eighth before each bar line, held into the next bar):
//      starts, durations and velocities equal note for note;
//   2. at least one pitch differs; every pitch is a tone of the note's chord (the next chord for an anticipation) and
//      inside the register;
//   3. a one-note-per-bar root line still gives a line that differs in at least one pitch, with the same rhythm;
//   4. an empty root line gives an empty line; an empty register is refused.
// Written and compiled; run in the owner's final test run (2026-12-12 direction). Usage: independent_bass_check.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "midigenesis/generators/bass_interaction.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::gen;

namespace {

int pcOf(int p) { return ((p % 12) + 12) % 12; }

const ChordEvent* chordAt(const Context& c, Tick t) {
    for (const auto& ch : c.chords)
        if (ch.start <= t && t < ch.start + ch.duration) return &ch;
    return nullptr;
}

int rootNear(int pcl, int target, int lo, int hi) {
    int best = -1;
    for (int p = lo; p <= hi; ++p)
        if (pcOf(p) == pcOf(pcl) && (best < 0 || std::abs(p - target) < std::abs(best - target))) best = p;
    return best;
}

bool tone(const ChordEvent& ch, int p) {
    return std::any_of(ch.pitchClasses.begin(), ch.pitchClasses.end(), [&](int x) { return pcOf(x) == pcOf(p); });
}

}  // namespace

MG_TEST_MAIN(independent_bass_check) {
    StrategyInput in;
    in.ctx = catalogFixtureContext();
    in.role = TrackRole::Bass;
    in.startBar = 0;
    in.bars = 4;
    in.low = 31;
    in.high = 55;
    const Tick beat = in.ctx.timeMap.ticksPerBeat(0), h = beat / 2;
    CHECK(h > 0);
    auto rootOfBar = [&](int b) { return rootNear(chordAt(in.ctx, in.ctx.barTick(b))->root, 40, in.low, in.high); };

    // 1. root line with anticipations.
    std::vector<Note> root;
    std::vector<Tick> anticipations;
    for (int b = 0; b < 4; ++b) {
        const Tick bs = in.ctx.barTick(b);
        CHECK(chordAt(in.ctx, bs) != nullptr);
        if (b == 0) root.push_back({0, bs, beat, rootOfBar(b), 100});
        root.push_back({0, bs + beat, beat, rootOfBar(b), 84});
        root.push_back({0, bs + 2 * beat, beat, rootOfBar(b), 84});
        if (b < 3) {
            root.push_back({0, bs + 3 * beat, h, rootOfBar(b), 80});
            root.push_back({0, bs + 3 * beat + h, h + beat, rootOfBar(b + 1), 105});
            anticipations.push_back(bs + 3 * beat + h);
        } else {
            root.push_back({0, bs + 3 * beat, beat, rootOfBar(b), 84});
        }
    }
    auto ind = bassint::independentBassLine(root, in);
    CHECK(ind.ok());
    const auto& v = ind.value();
    CHECK(v.size() == root.size());
    bool differs = false;
    for (std::size_t i = 0; i < v.size(); ++i) {
        CHECK(v[i].start == root[i].start && v[i].duration == root[i].duration && v[i].velocity == root[i].velocity);
        CHECK(v[i].pitch >= in.low && v[i].pitch <= in.high);
        if (v[i].pitch != root[i].pitch) differs = true;
        // 2. chord membership (anticipations: the next bar's chord).
        const bool anticipation = std::find(anticipations.begin(), anticipations.end(), v[i].start) != anticipations.end();
        const Tick at = anticipation ? v[i].start + h : v[i].start;
        const ChordEvent* ch = chordAt(in.ctx, at);
        CHECK(ch != nullptr && tone(*ch, v[i].pitch));
    }
    CHECK(differs);

    // 3. one note per bar.
    std::vector<Note> plain;
    for (int b = 0; b < 4; ++b) plain.push_back({0, in.ctx.barTick(b), 4 * beat, rootOfBar(b), 96});
    auto one = bassint::independentBassLine(plain, in);
    CHECK(one.ok() && one.value().size() == plain.size());
    bool oneDiffers = false;
    for (std::size_t i = 0; i < plain.size(); ++i) {
        CHECK(one.value()[i].start == plain[i].start && one.value()[i].duration == plain[i].duration);
        if (one.value()[i].pitch != plain[i].pitch) oneDiffers = true;
    }
    CHECK(oneDiffers);

    // 4. empty input, empty register.
    auto none = bassint::independentBassLine({}, in);
    CHECK(none.ok() && none.value().empty());
    StrategyInput bad = in;
    bad.low = 60;
    bad.high = 50;
    auto refused = bassint::independentBassLine(root, bad);
    CHECK(!refused.ok() && refused.error().code == "bass_interaction.infeasible");

    std::printf("independent_bass_check: OK\n");
    return 0;
}
