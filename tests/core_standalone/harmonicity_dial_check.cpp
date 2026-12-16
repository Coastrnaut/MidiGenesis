// MG-1477 core.melody.harmonicity_dial: the harmonicity dial of chord_tone_weighted moves the measured chord-tone share
// (harmony.chord_tone_ratio) in the same direction.
//   1. on the catalog fixture (D minor, i-VI-III-VII, 8 bars) and each seed 1..5, harmonicity 16 gives a higher
//      harmony.chord_tone_ratio than harmonicity 1;
//   2. over the five seeds together the ratio rises from 1 to 4 to 16;
//   3. without the dial the notes equal those with harmonicity 4 (the default, stored songs unchanged);
//   4. the dial is opt-in and runs 1..16 (registry: optIn, min 1, max 16, default 4); 17 is refused.
// Written and compiled; run in the owner's final test run (2026-12-12 direction). Usage: harmonicity_dial_check.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/generators/generators.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::gen;

namespace {
struct Ratio { int hit = 0, on = 0; double value = -1; };

Result<std::vector<Note>> melody(const Context& ctx, int seed, double h, bool withDial = true) {
    StrategyInput in;
    in.ctx = ctx;
    in.role = TrackRole::Lead;
    in.startBar = 0;
    in.bars = 8;
    in.low = 60;
    in.high = 84;
    if (withDial) in.params["harmonicity"] = h;
    return GeneratorRegistry::builtin().run("chord_tone_weighted", in, RandomStream(static_cast<std::uint64_t>(seed)));
}

double chordToneRatio(const Context& ctx, const std::vector<Note>& notes) {
    Composition c;
    c.timeMap = ctx.timeMap;
    c.key = ctx.key;
    c.chords = ctx.chords;
    Track t;
    t.name = "Lead";
    t.role = TrackRole::Lead;
    t.notes = notes;
    c.tracks.push_back(t);
    for (const auto& m : analysis::computeMetrics(c))
        if (m.id == "harmony.chord_tone_ratio") return m.unknown ? -1.0 : m.value;
    return -1.0;
}

// The same count by hand (on-beat notes inside a chord span, pitch class in the chord), for the pooled check.
Ratio count(const Context& ctx, const std::vector<Note>& notes) {
    Ratio r;
    const Tick beat = ctx.timeMap.ticksPerBeat(0);
    for (const auto& n : notes) {
        if (n.start % beat != 0) continue;
        const ChordEvent* ch = ctx.chordAt(n.start);
        if (!ch) continue;
        ++r.on;
        if (std::find(ch->pitchClasses.begin(), ch->pitchClasses.end(), ((n.pitch % 12) + 12) % 12) != ch->pitchClasses.end()) ++r.hit;
    }
    return r;
}
}  // namespace

MG_TEST_MAIN(harmonicity_dial_check) {
    const Context ctx = catalogFixtureContext();
    int pooled[3][2] = {{0, 0}, {0, 0}, {0, 0}};
    const double dial[3] = {1.0, 4.0, 16.0};
    for (int seed = 1; seed <= 5; ++seed) {
        double ratio[3];
        for (int k = 0; k < 3; ++k) {
            auto m = melody(ctx, seed, dial[k]);
            CHECK(m.ok() && !m.value().empty());
            ratio[k] = chordToneRatio(ctx, m.value());
            CHECK(ratio[k] >= 0.0);
            const Ratio c = count(ctx, m.value());
            pooled[k][0] += c.hit;
            pooled[k][1] += c.on;
        }
        if (!(ratio[2] > ratio[0])) std::fprintf(stderr, "seed %d: ratio %.3f at 1, %.3f at 16\n", seed, ratio[0], ratio[2]);
        CHECK(ratio[2] > ratio[0]);  // 1. per seed
    }
    // 2. pooled: 1 < 4 < 16
    CHECK(pooled[0][1] > 0 && pooled[1][1] > 0 && pooled[2][1] > 0);
    const double p1 = double(pooled[0][0]) / pooled[0][1], p4 = double(pooled[1][0]) / pooled[1][1], p16 = double(pooled[2][0]) / pooled[2][1];
    if (!(p1 < p4 && p4 < p16)) std::fprintf(stderr, "pooled %.3f %.3f %.3f\n", p1, p4, p16);
    CHECK(p1 < p4 && p4 < p16);
    // 3. default = 4
    for (int seed = 1; seed <= 5; ++seed) {
        auto a = melody(ctx, seed, 0.0, false), b = melody(ctx, seed, 4.0);
        CHECK(a.ok() && b.ok() && a.value().size() == b.value().size());
        for (std::size_t i = 0; i < a.value().size(); ++i) CHECK(a.value()[i].start == b.value()[i].start && a.value()[i].pitch == b.value()[i].pitch);
    }
    // 4. the parameter
    auto info = GeneratorRegistry::builtin().info("chord_tone_weighted");
    CHECK(info.ok());
    const auto& ps = info.value().params;
    auto it = std::find_if(ps.begin(), ps.end(), [](const ParamSpec& p) { return p.name == "harmonicity"; });
    CHECK(it != ps.end() && it->optIn && it->min == 1.0 && it->max == 16.0 && it->def == 4.0);
    CHECK(!melody(ctx, 1, 17.0).ok());
    std::printf("harmonicity_dial_check: OK\n");
    return 0;
}
