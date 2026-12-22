#pragma once
// MG-2706 (extends MG-748, R8-433): the counterfactual checks report, beside the frozen MG-748 harness
// (critique_counterfactual.h, unchanged). On one song it reuses the MG-748 plantings, frozen mapping table and arms and
// adds: magnitude rows against a frozen expectation table (version 1), class overlaps and ambiguous mentions, an
// unchanged control pair, single-property mutations of the MG-084 prompt adherence checker, a metric validation matrix
// with per-facet preservation rows, and a located melody audibility check. Construct: sensitivity and specificity of
// checks to planted edits; not musical judgement. Offline, 0 USD, deterministic, Qt-free; no metric is added or changed.
// Design: specs/2706-mg-2706-extends-mg-748-counterfactual-planted-fault-critique-harness/plan.md D1-D8.
#include <cstdint>
#include <functional>
#include <string>

#include "midigenesis/ai/ai.h"
#include "midigenesis/analysis/analysis.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::orch {

inline constexpr const char* kCounterfactualChecksSchema = "mg.critique.counterfactual_checks/1";
inline constexpr int kCounterfactualExpectationVersion = 1;
inline constexpr double kCounterfactualPreserveTolerance = 0.05;
inline constexpr int kMelodyRegisterGap = 3;  // semitones

// The frozen expectation table text (version 1) and its sha256.
const std::string& frozenCounterfactualExpectationText();
const char* frozenCounterfactualExpectationSha256();

// The checker under mutation: by default analysis::promptAdherence (MG-084).
using BriefChecker = std::function<analysis::AdherenceReport(const ai::ConstraintSet&, const Composition&)>;

struct CounterfactualChecksOptions {
    std::string songId = "song";
    std::uint64_t seed = 0;
    std::string expectationText;  // empty = the frozen table
    BriefChecker checker;         // empty = analysis::promptAdherence
};

// {status: scored|baseline_not_met, brief: {tempo, key, meter}, baseline: [...], rows: [{property, flipped[],
// single_property}]}. Mutations act on copies of the song.
Json briefCheckerMutations(const Composition& song, const BriefChecker& checker = {});

// {status: scored|not_applicable, reason: null|no_melody, gap, findings: [{bar, melody_track, masking_track,
// melody_low, melody_high, part_low, part_high, gap}]}.
Json melodyAudibility(const Composition& song);

// The whole report (contracts/counterfactual-checks.md). Errors: counterfactual_checks.expectation_changed,
// counterfactual_checks.expectation_invalid, and the MG-748 mapping errors.
Result<Json> runCounterfactualChecks(const Composition& song, const CounterfactualChecksOptions& options = {});

}  // namespace mg::orch
