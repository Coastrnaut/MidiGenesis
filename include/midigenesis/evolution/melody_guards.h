#pragma once
// MG-622 anti-gaming melody guards (research EP-5). A versioned, sourced table of melody guard bands used by the
// evolution tools (evolve.search, evolve.rank, evolve.refine) by default:
//   - hard bands (reject): interval entropy >= 0.5; range <= 36 semitones in a regenerated region;
//   - soft bands (alarm only): stepwise ratio <= 0.75; range <= 24 semitones (song scope: melody.range_usage < 1);
//     regenerated-region note count >= 0.5 x the count before;
//   - guard objectives (target bands added to the caller's objectives): melody.interval_entropy 0.5..0.85,
//     melody.stepwise_ratio 0.6..0.75, melody.range_usage 0.4..0.9.
// The bands are heuristic (taken from the research lab evidence and the metric registry's typical bands), not
// calibrated on a corpus, and they guard symbolic metrics: they are not judgements of musical quality.
// Region measures use the same formulas as melody.stepwise_ratio and melody.interval_entropy. Pure C++20, no Qt,
// no network, deterministic.
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/ranking.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::evo {

inline constexpr const char* kMelodyGuardsVersion = "mg.melody_guards.v1";
inline constexpr std::size_t kMinGuardIntervals = 8;  // fewer intervals: measures unknown, no hard guard fires

enum class GuardLevel { Reject, Alarm };
enum class GuardMeasure { IntervalEntropy, StepwiseRatio, RangeSemitones, NoteCountRatio };
std::string guardLevelName(GuardLevel l);        // "reject", "alarm"
std::string guardMeasureName(GuardMeasure m);    // "interval_entropy", "stepwise_ratio", "range_semitones", "note_count_ratio"

struct GuardBand {
    std::string id;
    GuardMeasure measure = GuardMeasure::IntervalEntropy;
    bool ceiling = false;  // true: value must be <= bound; false: value must be >= bound
    double bound = 0.0;
    GuardLevel level = GuardLevel::Reject;
    bool regionScope = true;
    bool songScope = false;
    std::string source;
};

struct GuardObjective {
    analysis::Objective objective;
    std::string source;
};

const std::vector<GuardBand>& defaultGuardBands();
const std::vector<GuardObjective>& defaultGuardObjectives();

struct MelodyMeasures {
    std::size_t notes = 0;
    std::size_t intervals = 0;
    std::size_t moving = 0;  // intervals != 0
    double stepwise = 0.0;
    double intervalEntropy = 0.0;
    int rangeSemitones = 0;
    bool known = false;  // intervals >= kMinGuardIntervals
};

// `line`: one note per onset, sorted by start (as the metrics' melody line).
MelodyMeasures measureMelodyLine(const std::vector<Note>& line);
// Notes of `t` starting in [from, to), highest pitch per onset, sorted by start.
std::vector<Note> regionLine(const Track& t, Tick from, Tick to);
// Melody carriers guarded in regenerated regions: Lead, Winds, Brass.
bool isMelodicRole(TrackRole r);

struct GuardRegion {
    std::size_t track = 0;  // index into Composition::tracks (same index in the before and after states)
    Tick from = 0, to = 0;  // [from, to)
    std::string label;      // e.g. "MELODY B2"
};

struct GuardFinding {
    std::string band;   // GuardBand::id
    std::string code;   // evolve.guard.<measure> (reject) or evolve.guard_alarm.<band id> (alarm)
    GuardLevel level = GuardLevel::Reject;
    std::string scope;  // region label or "song"
    double value = 0.0;
    double bound = 0.0;
    std::string message;
};

struct GuardReport {
    bool passed = true;  // no Reject finding
    std::vector<GuardFinding> findings;
    std::vector<std::pair<std::string, MelodyMeasures>> measures;  // per region (song scope: not listed)
    std::vector<std::string> alarmCodes() const;
    std::vector<std::string> rejectCodes() const;
    std::vector<std::string> codes() const;  // all, in finding order
};

GuardReport checkRegionGuards(const Composition& after, const Composition& before, const std::vector<GuardRegion>& regions,
                              const std::vector<GuardBand>& bands = defaultGuardBands());
// MG-2122 bass guard (contract: specs/2122-mg-2122-generation-engines-system-guard/contracts/bass-guard.md). A separate
// two-band table beside the melody table (which stays unchanged): `bass_collapse` (alarm, evolve.guard_alarm.bass_collapse)
// and `bass_note_floor` (reject, evolve.guard.bass_note_ratio, floor 0.5). Only regions on Bass-role tracks are checked;
// the bass line is the lowest note per onset. Heuristic guards on symbolic measures, not judgements of musical quality.
inline constexpr const char* kBassGuardsVersion = "mg.bass_guards.v1";
inline constexpr std::size_t kMinBassCollapseNotes = 4;  // a one-pitch line needs at least this many notes to be a collapse
const std::vector<GuardBand>& defaultBassGuardBands();

struct BassMeasures {
    std::size_t before = 0, after = 0;                  // bass-line notes in the region before and after the edit
    std::size_t distinctBefore = 0, distinctAfter = 0;  // distinct pitches of those lines
    std::optional<double> ratio;                        // after / before; unset when the region had no notes before
};
// Notes of `t` starting in [from, to), lowest pitch per onset, sorted by start.
std::vector<Note> bassRegionLine(const Track& t, Tick from, Tick to);
BassMeasures measureBassRegion(const Track& after, const Track& before, Tick from, Tick to);
// For each region on a Bass-role track with at least one note before: ratio < 0.5 gives the reject finding
// `bass_note_floor` and then the alarm `bass_collapse`; otherwise one distinct pitch over at least kMinBassCollapseNotes
// notes, where the line had at least two distinct pitches before, gives the alarm `bass_collapse`. Other regions: none.
GuardReport checkBassRegionGuards(const Composition& after, const Composition& before, const std::vector<GuardRegion>& regions);
// Song scope from metric values: melody.interval_entropy, melody.stepwise_ratio, melody.range_usage (unknown: no finding).
GuardReport checkSongGuards(const std::vector<analysis::MetricValue>& metrics, const std::vector<GuardBand>& bands = defaultGuardBands());
// Merges reports (findings and measures concatenated; passed = both passed).
GuardReport mergeReports(GuardReport a, const GuardReport& b);

// The caller's objectives followed by the guard objectives (when enabled); a guard objective whose metric the caller
// already states is skipped (the caller's objective takes precedence; the bands still apply).
std::vector<analysis::Objective> withGuardObjectives(std::vector<analysis::Objective> user, bool enabled);
// Band ids with a Reject finding in `now` and none in `start` (refine: no new hard violation).
std::vector<std::string> newHardFindings(const GuardReport& start, const GuardReport& now);

struct GuardedRanked {
    analysis::RankedCandidate ranked;  // from the library ranking on the (extended) objectives
    GuardReport guard;                 // song scope (empty when guards are off)
    std::optional<bool> gatePassed;    // as given by the caller
    bool eligible = true;              // guard passed (when on) and gate passed (when required)
    std::size_t rank = 0;              // final position
};
struct GuardedRanking {
    analysis::RankingResult library;
    std::vector<GuardedRanked> ranked;  // eligible first, library order inside each group
};
// gatePassed: empty or one entry per candidate. With guards off and requireGate false the order is the library order.
Result<GuardedRanking> rankWithGuards(const std::vector<analysis::RankCandidate>& candidates, const std::vector<std::optional<bool>>& gatePassed,
                                      analysis::RankingOptions options, bool guards, bool requireGate);

}  // namespace mg::evo
