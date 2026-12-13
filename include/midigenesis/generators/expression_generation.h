#pragma once
// MG-248 expression generation: six seeded, bounded strategies that change only velocity, timing, duration and
// articulation of a seeded base line by exact rules, preserving the note lifecycle (same pitches, order and count)
// and the global duration (span start, bar lines and span end kept). Rule-based shaping in the spirit of performance
// rule systems; original constants and implementation; no perceptual claim. Pure C++20, no Qt.
// See specs/248-mg-248-expression-generation.
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen::ex {

inline constexpr int kMinSpan = 12;      // high - low
inline constexpr int kMaxSteps = 8192;   // half-beat steps per run

// The legato half-beat base line every strategy draws first from its stream (notes of 1 or 2 half beats truncated at
// bar ends, rank walk of -2..+2 reflected, velocity 80). Errors: expr.infeasible, expr.budget.
Result<std::vector<Note>> baseLine(const StrategyInput& in, RandomStream& rng);
// Cadence ritardando map x / 2 + x^2 / 2 on [0, 1].
double ritardandoMap(double x);
// Rubato map: (1 + r) x for x <= 1/2, (1 + r) / 2 + (1 - r)(x - 1/2) otherwise.
double rubatoMap(double x, double r);
// Metric weight of tick t: 3 bar line, 2 other strong beat, 1 other beat, 0 off the beat.
int metricWeight(const Context& ctx, Tick t);

// The notes strategy `id` renders from the stream the registered strategy receives (sorted by start, then pitch).
// Errors: expr.infeasible, expr.budget, expr.unknown_strategy.
Result<std::vector<Note>> expressionStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng);

// MG-1536: applies strategy `id`'s rule to given notes instead of a generated line
// (contract: specs/1536-mg-1536-generation-engines-musician-create-part-1-of-2-part-2/contracts/shape-expression.md).
// Note i of the result is note i of `notes`; only velocity, start, duration and articulation change, never the pitch,
// and no note is added or removed. Durations stay >= 1. No ex_* rule shapes tempo map, sustain pedal or controllers.
// Errors: expr.unknown_strategy, expr.infeasible (fewer than one bar or two beats per bar), expr.outside_window (a note
// starting outside bars [in.startBar, in.startBar + in.bars)).
Result<std::vector<Note>> shapeExpression(const std::string& id, const std::vector<Note>& notes, const StrategyInput& in, RandomStream& rng);

// MG-1536 (opt-in, lead 2026-12-12): the tempo map, sustain pedal and expression controller that go with strategy `id`
// over the window of `in` (bars [in.startBar, in.startBar + in.bars)). Nothing here reads or changes a pitch.
//  - tempo (only ex_cadence_ritardando and ex_rubato_compensation shape time; other ids give no tempo change): a
//    factor over the window, applied to the song's own tempo map. ritardando: the last bar slows beat by beat by
//    (1 - kRitardDepth * ritardandoMap(k / beats)), k = 1..beats; rubato: each bar's first half by 1 / (1 + kRubato)
//    and second half by 1 / (1 - kRubato), so a bar at a steady tempo keeps its length in seconds. A change is written
//    at every factor start and at every original tempo change inside the scaled region (original tempo there times
//    the factor), and the tempo sounding at the window end is restored there. Lead 2026-12-12: the song's tempo
//    changes, also in the middle of a bar, are kept, never replaced by the bar-1 tempo.
//  - pedal (CC64): a legato pedal change at every chord onset in the window (up at the onset, down one 32nd later) and
//    up at the window end; with no chords, one change per bar line.
//  - expression (CC11): one value per beat that has a note onset, the mean velocity of the notes starting in that beat
//    (clamped 1..127), written only when it changes.
// Errors: expr.unknown_strategy, expr.infeasible (fewer than one bar or two beats per bar).
inline constexpr double kRitardDepth = 0.2;
inline constexpr double kRubato = 0.1;
inline constexpr int kPedalController = 64;
inline constexpr int kExpressionController = 11;
struct ExpressionControlOptions {
    bool tempo = false;
    bool pedal = false;
    bool expression = false;
};
struct ExpressionControls {
    std::vector<TempoChange> tempos;   // sorted by tick
    std::vector<ControlEvent> controls;  // ControlChange events, sorted by tick then controller
};
// True for the two strategies whose rule moves time (ex_cadence_ritardando, ex_rubato_compensation).
bool shapesTime(const std::string& id);
// `shaped` with the start and duration of note i of `original` (velocity and articulation kept): with a tempo map the
// strategy's timing is carried by the tempo, so the notes must not move as well (lead 2026-12-12: no double timing).
std::vector<Note> keepTiming(const std::vector<Note>& shaped, const std::vector<Note>& original);
Result<ExpressionControls> expressionControls(const std::string& id, const std::vector<Note>& shaped, const StrategyInput& in,
                                              const ExpressionControlOptions& options);

// Appends the six MG-248 strategies (ex_*). Called at the end of registerBuiltinStrategies.
void registerExpressionStrategies(GeneratorRegistry& r);

}  // namespace mg::gen::ex
