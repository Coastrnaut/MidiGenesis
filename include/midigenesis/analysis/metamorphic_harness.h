#pragma once
// MG-711 (R6-137) property-based harness. Contract:
// specs/711-mg-711-property-based-harness-with-seeded-generation-an/contracts/property-harness.md.
// A seeded score generator with size control, a relation runner that applies an MG-707 relation (or MG-287's velocity
// scaling) to generated scores and judges a metric against its MG-712 declaration, and an integrated greedy shrinker
// that reduces a violation to a minimal, replayable counterexample (MGL text, SMF bytes, JSON record). Every run reports
// cases tried, inapplicable, unknown and not-checkable cases and, when none is found, the rule-of-three bound on the
// violation rate it could detect. Basis: Claessen & Hughes 2000, doi:10.1145/351240.351266; MacIver et al. 2019,
// doi:10.21105/joss.01891. Part of mg_core: no Qt, no network, no file I/O, no clock, no global random state.
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/metamorphic_relations.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis::pbt {

inline constexpr const char* kRunSchema = "midigenesis.r6.property_run.v1";
inline constexpr const char* kCounterexampleSchema = "midigenesis.r6.property_counterexample.v1";
inline constexpr std::uint64_t kDefaultSeed = 20261203;
inline constexpr int kMaxShrinkSteps = 2000;
inline constexpr double kVelocityScale = 0.82;  // MG-287's velocity perturbation at its tested step

struct GenSize {
    int maxTracks = 3;       // pitched tracks, 1..8
    int maxBars = 8;         // 1..64
    int maxNotesPerBar = 6;  // per track and bar, 0..32
    bool drums = true;       // a drum track on channel 10 may be added
    bool sections = true;    // 1..3 sections covering the bars
};

// splitmix64 over (seed, index): the seed of case `index`, independent of the other cases.
std::uint64_t caseSeed(std::uint64_t seed, std::uint64_t index);
// Deterministic song from one case seed (no clock, no global state).
Composition generateScore(std::uint64_t caseSeed, const GenSize& size = {});

// One relation application: the MG-712 relation key and its parameters.
struct RelationCase {
    std::string relation;
    mr::RelationParams params;
    std::string description;  // e.g. "transpose +3", "tempo_scale x3/2"
};
// Parameters drawn from the case seed for `relation` on `score` (permutation sizes follow the score).
RelationCase drawCase(const std::string& relation, std::uint64_t caseSeed, const Composition& score);

struct Applied {
    mr::CaseOutcome outcome = mr::CaseOutcome::Applied;
    std::string reason;  // inapplicable reason code
    Composition score;
};
// Applies the case; unknown relation keys and bad parameters are inapplicable with the error code as reason.
Applied applyCase(const Composition& score, const RelationCase& c);

enum class Verdict { Pass, Violation, Inapplicable, Unknown, NotCheckable };
std::string verdictName(Verdict v);  // pass | violation | inapplicable | unknown | not_checkable
// invariant: |after - before| <= tolerance; equivariant "x 1/f" (tempo_scale): |after - before / f| <= 1e-5 max(1,|before|);
// known-change / undeclared: not checkable; either value missing: unknown.
Verdict judge(const MetricRelation& decl, std::optional<double> before, std::optional<double> after, const RelationCase& c);

using MetricFn = std::function<std::optional<double>(const Composition&)>;
struct MetricUnderTest {
    std::string id;
    MetricFn fn;
    MetricRelation decl;  // the declaration judged (its tolerance unless overridden)
};
// MG-722 (R6-139): the harness self-check used by `studio validity metamorphic --component canary`: the R6-137 planted
// bug, id "canary.mean_pitch" (mean absolute pitch of the pitched notes, nullopt without one), declared invariant under
// transpose (tolerance 1e-9). It reads absolute pitch, so a working harness must report a violation. Never registered.
inline constexpr const char* kCanaryMetricId = "canary.mean_pitch";
MetricUnderTest canaryMetric();
// A registered metric (raw value, unknown -> nullopt) with its MG-712 declaration for `relation`; nullopt for unknown
// ids, unknown relations and the audio family (it renders the whole piece).
std::optional<MetricUnderTest> registryMetric(const std::string& id, const std::string& relation);

struct RunConfig {
    std::uint64_t seed = kDefaultSeed;
    int cases = 1000;
    GenSize size;
    bool stopAtFirstViolation = true;
    bool shrink = true;
    int maxShrinkSteps = kMaxShrinkSteps;
};

struct Counterexample {
    Composition score;  // minimal song
    int caseIndex = 0;
    std::uint64_t caseSeed = 0;
    RelationCase relationCase;
    std::optional<double> before, after;
    std::size_t notes = 0;  // notes over all tracks
    int stepsTried = 0, stepsAccepted = 0;
    std::string endReason;  // fixpoint | step_limit
    std::size_t originalNotes = 0;
};

struct RunReport {
    std::string metric, relation, kind, map;
    double tolerance = 0.0;
    std::uint64_t seed = 0;
    int cases = 0, applied = 0, identity = 0, unknown = 0, notCheckable = 0, passed = 0, violations = 0;
    std::map<std::string, int> inapplicable;  // reason -> count
    int firstViolation = -1;                  // case index, -1 when none
    std::optional<double> detectableRateBound;  // 3 / passed (checked) cases when no violation, else none
    std::optional<Counterexample> counterexample;
};

RunReport runProperty(const MetricUnderTest& metric, const std::string& relation, const RunConfig& cfg = {});
// Greedy shrinking of a violating case (fixed pass order: tracks, sections, bars, notes, durations, values) until a
// fixpoint or maxSteps tried steps; every accepted step keeps the case applicable and violating.
Counterexample shrinkCounterexample(const MetricUnderTest& metric, const Composition& score, const RelationCase& c, int maxSteps = kMaxShrinkSteps);

Json reportJson(const RunReport& r);
struct CounterexampleFiles {
    std::string mgl;                // decompiled and formatted MGL text
    std::vector<std::uint8_t> smf;  // SMF bytes of the minimal song
    std::string json;               // midigenesis.r6.property_counterexample.v1 record (dump(2), LF)
};
// Errors: pbt.no_counterexample, pbt.decompile (with the decompiler's first error).
Result<CounterexampleFiles> counterexampleFiles(const RunReport& r);

std::size_t noteCount(const Composition& c);

}  // namespace mg::analysis::pbt
