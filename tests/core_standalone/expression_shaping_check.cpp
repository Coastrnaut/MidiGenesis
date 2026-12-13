// MG-1536 backlog.cap_0180.ac02_expression_shapes_existing_notes: the six ex_* expression strategies shape a given part
// (velocity, timing, duration, articulation) without changing any pitch and without generating their own line
// (specs/1536-mg-1536-generation-engines-musician-create-part-1-of-2-part-2).
// On a fixed four-bar 4/4 part (a melody plus one two-note chord), for every id:
//   1. same note count, and note i keeps the pitch of note i;
//   2. every duration positive, every start inside the bars;
//   3. at least one velocity, start, duration or articulation changed;
//   4. identical when run twice from the same seed;
// planted failure: the generating strategy (expressionStrategy) gives other pitches or another count;
// a note outside the bars gives expr.outside_window; an unknown id gives expr.unknown_strategy; an empty part gives an
// empty result.
// 5. (lead 2026-12-12: tempo map, sustain pedal and controllers) ex::expressionControls, opt-in: no option gives nothing;
//    ritardando slows the last bar beat by beat below the base and restores it at the end; rubato keeps each bar's
//    length in seconds; strategies that do not shape time give no tempo change; the pedal changes at every chord onset
//    (0 then 127) and is up at the end; CC11 sits on beats, inside 1..127, never repeats a value in a row.
// 6. (lead 2026-12-12, second read) a song with its own tempo changes, one in the middle of a bar: the shaped tempo at
//    every written point is the song's tempo there times the strategy's factor, a point is written at each of the
//    song's changes inside the shaped region, the window end gets back the tempo sounding there (90, never the bar-1
//    tempo); keepTiming keeps the given starts and durations and the shaped velocities.
// Written and compiled; run in the owner's final test run (2026-12-12 direction). Usage: expression_shaping_check.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/random.h"
#include "midigenesis/generators/expression_generation.h"
#include "midigenesis/generators/generators.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::gen;

namespace {

const std::vector<std::string> kIds = {"ex_phrase_crescendo", "ex_cadence_ritardando", "ex_articulation_contrast",
                                       "ex_accent_shaping", "ex_rubato_compensation", "ex_ensemble_timing"};

bool sameNotes(const std::vector<Note>& a, const std::vector<Note>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (a[i].start != b[i].start || a[i].duration != b[i].duration || a[i].pitch != b[i].pitch ||
            a[i].velocity != b[i].velocity || a[i].articulation != b[i].articulation)
            return false;
    return true;
}

}  // namespace

MG_TEST_MAIN(expression_shaping_check) {
    StrategyInput in;
    in.ctx = catalogFixtureContext();
    in.role = TrackRole::Lead;
    in.startBar = 0;
    in.bars = 4;
    in.low = 55;
    in.high = 84;
    const Tick beat = in.ctx.timeMap.ticksPerBeat(0);
    const Tick bar = in.ctx.barTick(1) - in.ctx.barTick(0);
    CHECK(beat > 0 && bar == 4 * beat);

    // The given part: quarter notes over four bars (D minor), with a two-note chord on beat 3 of bar 2.
    const int line[16] = {62, 64, 65, 67, 69, 67, 65, 64, 62, 65, 69, 72, 70, 69, 67, 62};
    std::vector<Note> part;
    for (int i = 0; i < 16; ++i) part.push_back({0, static_cast<Tick>(i) * beat, beat, line[i], 80});
    part.push_back({0, 6 * beat, 2 * beat, 57, 72});  // chord tone under the melody note at 6 beats
    const Tick end = in.ctx.barTick(4);

    for (const auto& id : kIds) {
        RandomStream rng(17);
        auto shaped = ex::shapeExpression(id, part, in, rng);
        if (!shaped.ok()) std::fprintf(stderr, "%s: %s\n", id.c_str(), shaped.error().message.c_str());
        CHECK(shaped.ok());
        const auto& v = shaped.value();
        // 1. count and pitches kept, in order.
        CHECK(v.size() == part.size());
        bool changed = false;
        for (std::size_t i = 0; i < v.size(); ++i) {
            CHECK(v[i].pitch == part[i].pitch);
            // 2. positive durations inside the bars.
            CHECK(v[i].duration >= 1);
            CHECK(v[i].start >= 0 && v[i].start < end);
            if (v[i].velocity != part[i].velocity || v[i].start != part[i].start || v[i].duration != part[i].duration ||
                v[i].articulation != part[i].articulation)
                changed = true;
        }
        // 3. the strategy shaped the part.
        if (!changed) std::fprintf(stderr, "%s changed nothing\n", id.c_str());
        CHECK(changed);
        // 4. deterministic.
        RandomStream again(17);
        auto twice = ex::shapeExpression(id, part, in, again);
        CHECK(twice.ok() && sameNotes(twice.value(), v));

        // Planted failure: the generating strategy writes its own line, so it fails the pitch rule.
        RandomStream gen(17);
        auto generated = ex::expressionStrategy(id, in, gen);
        CHECK(generated.ok());
        bool samePitches = generated.value().size() == part.size();
        for (std::size_t i = 0; samePitches && i < part.size(); ++i) samePitches = generated.value()[i].pitch == part[i].pitch;
        CHECK(!samePitches);
    }

    // Refusals and the empty part.
    std::vector<Note> outside = part;
    outside.push_back({0, end, beat, 62, 80});
    RandomStream r1(1);
    auto o = ex::shapeExpression("ex_accent_shaping", outside, in, r1);
    CHECK(!o.ok() && o.error().code == "expr.outside_window");
    RandomStream r2(1);
    auto u = ex::shapeExpression("ex_not_a_strategy", part, in, r2);
    CHECK(!u.ok() && u.error().code == "expr.unknown_strategy");
    RandomStream r3(1);
    auto e = ex::shapeExpression("ex_phrase_crescendo", {}, in, r3);
    CHECK(e.ok() && e.value().empty());

    // 5. tempo map, sustain pedal and expression controller.
    {
        RandomStream rs(17);
        auto shaped = ex::shapeExpression("ex_cadence_ritardando", part, in, rs);
        CHECK(shaped.ok());
        const auto none = ex::expressionControls("ex_cadence_ritardando", shaped.value(), in, {});
        CHECK(none.ok() && none.value().tempos.empty() && none.value().controls.empty());
        ex::ExpressionControlOptions all;
        all.tempo = all.pedal = all.expression = true;
        double base = 120.0;
        for (const auto& t : in.ctx.timeMap.tempos())
            if (t.tick <= 0) base = t.bpm();

        const auto rit = ex::expressionControls("ex_cadence_ritardando", shaped.value(), in, all);
        CHECK(rit.ok());
        const auto& tr = rit.value().tempos;
        CHECK(tr.size() == 5);
        for (std::size_t k = 0; k + 1 < tr.size(); ++k) {
            CHECK(tr[k].tick == in.ctx.barTick(3) + static_cast<Tick>(k) * beat);
            CHECK(tr[k].bpm() < base);
            if (k > 0) CHECK(tr[k].bpm() <= tr[k - 1].bpm());
        }
        CHECK(tr.back().tick == end && std::abs(tr.back().bpm() - base) < 0.01);

        const auto rub = ex::expressionControls("ex_rubato_compensation", shaped.value(), in, all);
        CHECK(rub.ok() && rub.value().tempos.size() == 9);
        for (int b = 0; b < 4; ++b) {
            const double slow = rub.value().tempos[2 * b].bpm(), fast = rub.value().tempos[2 * b + 1].bpm();
            CHECK(slow < base && fast > base);
            CHECK(std::abs((1.0 / slow + 1.0 / fast) - 2.0 / base) < 1e-4);  // the bar keeps its length in seconds
        }

        const auto acc = ex::expressionControls("ex_accent_shaping", shaped.value(), in, all);
        CHECK(acc.ok() && acc.value().tempos.empty() && !acc.value().controls.empty());

        int pedal = 0, onsets = 0;
        for (const auto& ch : in.ctx.chords) onsets += ch.start >= 0 && ch.start < end ? 1 : 0;
        int previous = -1;
        Tick lastTick = -1;
        for (const auto& c : rit.value().controls) {
            CHECK(c.type == ControlType::ControlChange && c.tick >= lastTick && c.tick <= end);
            lastTick = c.tick;
            if (c.a == ex::kPedalController) {
                CHECK(c.b == 0 || c.b == 127);
                pedal += c.b == 0 ? 1 : 0;
            } else {
                CHECK(c.a == ex::kExpressionController && c.b >= 1 && c.b <= 127 && c.tick % beat == 0 && c.b != previous);
                previous = c.b;
            }
        }
        CHECK(pedal == (onsets > 0 ? onsets : 4) + 1);  // one change per chord onset (or bar line) and up at the end
        const ControlEvent* lastPedal = nullptr;
        for (const auto& c : rit.value().controls)
            if (c.a == ex::kPedalController) lastPedal = &c;
        CHECK(lastPedal && lastPedal->tick == end && lastPedal->b == 0);
        auto bad = ex::expressionControls("ex_not_a_strategy", shaped.value(), in, all);
        CHECK(!bad.ok() && bad.error().code == "expr.unknown_strategy");
    }

    // 6. the song's own tempo map is kept and scaled.
    {
        StrategyInput tin = in;
        tin.ctx.timeMap.setTempo(0, 120.0);
        const Tick midBar1 = tin.ctx.barTick(1) + beat;           // 100 bpm from beat 2 of bar 1
        const Tick midBar3 = tin.ctx.barTick(3) + beat + beat / 2;  // 90 bpm from the middle of beat 2 of bar 3
        tin.ctx.timeMap.setTempo(midBar1, 100.0);
        tin.ctx.timeMap.setTempo(midBar3, 90.0);
        auto songAt = [&](Tick t) { return t >= midBar3 ? 90.0 : t >= midBar1 ? 100.0 : 120.0; };
        RandomStream rs(17);
        auto shaped = ex::shapeExpression("ex_cadence_ritardando", part, tin, rs);
        CHECK(shaped.ok());
        ex::ExpressionControlOptions tempoOnly;
        tempoOnly.tempo = true;
        const auto rit = ex::expressionControls("ex_cadence_ritardando", shaped.value(), tin, tempoOnly);
        CHECK(rit.ok());
        const auto& tr = rit.value().tempos;
        bool atChange = false;
        for (std::size_t k = 0; k + 1 < tr.size(); ++k) {
            const Tick t = tr[k].tick;
            CHECK(t >= tin.ctx.barTick(3) && t < end);
            const int beatNo = static_cast<int>((t - tin.ctx.barTick(3)) / beat) + 1;  // 1..4
            const double factor = 1.0 - ex::kRitardDepth * ex::ritardandoMap(static_cast<double>(beatNo) / 4.0);
            CHECK(std::abs(tr[k].bpm() - songAt(t) * factor) < 0.05);
            atChange = atChange || t == midBar3;
        }
        CHECK(atChange);
        CHECK(tr.back().tick == end && std::abs(tr.back().bpm() - 90.0) < 0.01);  // never pulled back to 120

        const auto rub = ex::expressionControls("ex_rubato_compensation", shaped.value(), tin, tempoOnly);
        CHECK(rub.ok());
        bool rubAtChange = false;
        for (std::size_t k = 0; k + 1 < rub.value().tempos.size(); ++k) {
            const Tick t = rub.value().tempos[k].tick;
            const int b = static_cast<int>((t - tin.ctx.barTick(0)) / bar);
            const bool firstHalf = t < tin.ctx.barTick(b) + bar / 2;
            const double factor = firstHalf ? 1.0 / (1.0 + ex::kRubato) : 1.0 / (1.0 - ex::kRubato);
            CHECK(std::abs(rub.value().tempos[k].bpm() - songAt(t) * factor) < 0.05);
            rubAtChange = rubAtChange || t == midBar1;
        }
        CHECK(rubAtChange);
        CHECK(std::abs(rub.value().tempos.back().bpm() - 90.0) < 0.01);

        // No double timing: with a tempo map the notes keep the given timing; velocities stay shaped.
        const auto kept = ex::keepTiming(shaped.value(), part);
        CHECK(kept.size() == part.size());
        for (std::size_t i = 0; i < kept.size(); ++i) {
            CHECK(kept[i].start == part[i].start && kept[i].duration == part[i].duration);
            CHECK(kept[i].velocity == shaped.value()[i].velocity && kept[i].pitch == part[i].pitch);
        }
        CHECK(ex::shapesTime("ex_cadence_ritardando") && ex::shapesTime("ex_rubato_compensation") && !ex::shapesTime("ex_accent_shaping"));
    }

    std::printf("expression_shaping_check: OK\n");
    return 0;
}
