// MG-1537 backlog.cap_0180.ac03_melody_keeps_anchor_notes: melody generation keeps every fixed anchor note at its time
// and pitch and joins the anchors with lines the melody rules accept
// (specs/1537-mg-1537-generation-engines-musician-create-part-1-of-2-part-3).
// Checks, on four bars of the D minor catalogue fixture (register 55-84, leap limit 7):
//   1. each of three anchors (one off the beat and shorter than a beat) is a note with its start, length, pitch, velocity;
//   2. every pitch in the register, every interval between neighbours at most 7 (recomputed here);
//   3. notes follow each other without overlap or gap from the first bar to the end of the last;
//   4. same anchors and seed give the same notes;
//   5. no anchors: a full line, not an error;
//   6. refusals: out of register, overlapping anchors, a zero-length anchor, back-to-back anchors an octave apart.
//   7. (make-up coverage, amendment 001) every free note has velocity 96 or 82, and 96 on a bar line.
// Written and compiled; run in the owner's final test run (2026-12-12 direction). Usage: melody_anchor_check.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "midigenesis/core/random.h"
#include "midigenesis/generators/melody_search.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::gen;

namespace {

bool sameNotes(const std::vector<Note>& a, const std::vector<Note>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (a[i].start != b[i].start || a[i].duration != b[i].duration || a[i].pitch != b[i].pitch || a[i].velocity != b[i].velocity)
            return false;
    return true;
}

std::string codeOf(const Result<std::vector<Note>>& r) { return r ? std::string() : r.error().code; }

}  // namespace

MG_TEST_MAIN(melody_anchor_check) {
    StrategyInput in;
    in.ctx = catalogFixtureContext();
    in.role = TrackRole::Lead;
    in.startBar = 0;
    in.bars = 4;
    in.low = 55;
    in.high = 84;
    const Tick beat = in.ctx.timeMap.ticksPerBeat(0);
    const Tick t0 = in.ctx.barTick(0), t1 = in.ctx.barTick(4);
    CHECK(beat >= 4 && t1 - t0 == 16 * beat);

    const std::vector<search::MelodyAnchor> anchors = {
        {t0, beat, 62, 100},                                // opening D, bar 1 beat 1
        {t0 + 6 * beat + beat / 2, beat / 2, 69, 110},      // A, off the beat in bar 2, half a beat long
        {t0 + 15 * beat, beat, 62, 90},                     // closing D, last beat
    };

    RandomStream rng(42);
    auto r = search::anchoredMelody(in, anchors, 7, rng);
    if (!r) std::fprintf(stderr, "%s: %s\n", r.error().code.c_str(), r.error().message.c_str());
    CHECK(r.ok());
    const auto& v = r.value();

    // 1. every anchor kept.
    for (const auto& a : anchors) {
        bool found = false;
        for (const auto& n : v)
            if (n.start == a.start && n.duration == a.duration && n.pitch == a.pitch && n.velocity == a.velocity) found = true;
        if (!found) std::fprintf(stderr, "anchor at %lld dropped or moved\n", static_cast<long long>(a.start));
        CHECK(found);
    }
    // 2. range and leap; 3. contiguous, no overlap.
    CHECK(!v.empty() && v.front().start == t0 && v.back().end() == t1);
    for (std::size_t i = 0; i < v.size(); ++i) {
        CHECK(v[i].pitch >= in.low && v[i].pitch <= in.high);
        CHECK(v[i].duration > 0);
        if (i > 0) {
            CHECK(v[i].start == v[i - 1].end());
            CHECK(std::abs(v[i].pitch - v[i - 1].pitch) <= 7);
        }
    }
    // 7. free-note velocities.
    for (const auto& n : v) {
        const bool anchor = std::any_of(anchors.begin(), anchors.end(), [&](const search::MelodyAnchor& a) { return a.start == n.start; });
        if (anchor) continue;
        CHECK(n.velocity == 96 || n.velocity == 82);
        if ((n.start - t0) % (4 * beat) == 0) CHECK(n.velocity == 96);
    }
    // 4. deterministic.
    RandomStream again(42);
    auto r2 = search::anchoredMelody(in, anchors, 7, again);
    CHECK(r2.ok() && sameNotes(r2.value(), v));

    // 5. no anchors.
    RandomStream open(3);
    auto none = search::anchoredMelody(in, {}, 7, open);
    CHECK(none.ok() && !none.value().empty() && none.value().back().end() == t1);

    // 6. refusals.
    RandomStream q(1);
    CHECK(codeOf(search::anchoredMelody(in, {{t0, beat, 90, 96}}, 7, q)) == "melody.anchor_out_of_range");
    CHECK(codeOf(search::anchoredMelody(in, {{t1, beat, 62, 96}}, 7, q)) == "melody.anchor_out_of_range");
    // make-up T011: starts inside the last bar, ends past it.
    CHECK(codeOf(search::anchoredMelody(in, {{t1 - beat, 2 * beat, 62, 96}}, 7, q)) == "melody.anchor_out_of_range");
    // make-up T012: anchors on every beat leave no free note; the result is the anchors themselves.
    {
        std::vector<search::MelodyAnchor> all;
        for (Tick t = t0; t < t1; t += beat) all.push_back({t, beat, 62 + static_cast<int>(((t - t0) / beat) % 3), 90});
        RandomStream w(4);
        auto full = search::anchoredMelody(in, all, 7, w);
        CHECK(full.ok() && full.value().size() == all.size());
        if (full.ok() && full.value().size() == all.size())
            for (std::size_t i = 0; i < all.size(); ++i)
                CHECK(full.value()[i].start == all[i].start && full.value()[i].duration == all[i].duration &&
                      full.value()[i].pitch == all[i].pitch && full.value()[i].velocity == all[i].velocity);
    }
    CHECK(codeOf(search::anchoredMelody(in, {{t0, 2 * beat, 62, 96}, {t0 + beat, beat, 65, 96}}, 7, q)) == "melody.anchor_overlap");
    CHECK(codeOf(search::anchoredMelody(in, {{t0, 0, 62, 96}}, 7, q)) == "melody.anchor_invalid");
    CHECK(codeOf(search::anchoredMelody(in, {{t0, beat, 62, 0}}, 7, q)) == "melody.anchor_invalid");
    CHECK(codeOf(search::anchoredMelody(in, {{t0, beat, 62, 128}}, 7, q)) == "melody.anchor_invalid");
    CHECK(codeOf(search::anchoredMelody(in, {{t0, beat, 62, 96}}, -1, q)) == "melody.anchor_invalid");
    CHECK(codeOf(search::anchoredMelody(in, {{t0, beat, 62, 96}, {t0 + beat, beat, 74, 96}}, 7, q)) == "melody.anchor_infeasible");

    std::printf("melody_anchor_check: OK\n");
    return 0;
}
