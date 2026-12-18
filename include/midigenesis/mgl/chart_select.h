#pragma once
// MG-3620 amendment 001 (F13 T009): the proposal selector. Each proposal carries the identity report of its candidate
// against its own parent (mg.chart.identity/1) and its unrounded CHART and MIDI deltas. A link group of returns passes
// as a whole: one member failing on a verdict check (owner decision 128) leaves the whole proposal unselected, whatever
// the deltas and note counts. Reads values only: no file, network or provider. Qt-free. Deterministic.
// Spec: specs/3620-mg-3620-reader-diagnostics/amendments/001.md.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"

namespace mg::chart {

inline constexpr const char* kSelectionSchema = "mg.chart.selection/1";
inline constexpr double kDualGainEpsilon = 1e-9;  // the morph screen's dual-gain threshold

struct ProposalInput {
    std::string id;
    Json identity;                      // mg.chart.identity/1 report of the candidate against its parent
    std::optional<double> chartDelta;   // unrounded; missing counts as no gain
    std::optional<double> midiDelta;
};

// {schema, selected (id or null), decisions: [{id, status selected|eligible|unselected, reason, link, member, check}]},
// decisions in input order. Reasons, first that applies: linked_member, identity, identity_unknown, no_dual_gain.
// Ranking of eligible proposals: larger smaller delta, then larger sum, then earlier input.
Json selectProposals(const std::vector<ProposalInput>& proposals);

}  // namespace mg::chart
