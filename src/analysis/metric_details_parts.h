#pragma once
// MG-2997: internal (not installed) declarations of the four metric-detail functions. Each is defined beside its metric
// in the family file, so it runs the metric's own computation; src/analysis/metric_details.cpp adds the common fields and
// the parity guard. Kept apart from metric_families.h, which is under the seam-contract freeze
// (tests/r6/seams/seam_contract_frozen.cmake).
#include <cstddef>
#include <optional>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/json.h"

namespace mg::analysis::detail {

// `section` holds the family fields of mg.metric.details/1 (data-model.md); `value` is the metric's value from that
// same computation.
struct MetricDetailsPart {
    Json section = Json::object();
    MetricValue value;
};
MetricDetailsPart harmonicDetails(const Composition& c, const HarmonicSettings& s);  // harmony.chord_tone_duration
MetricDetailsPart formDetails(const Composition& c);                                 // form.repeated_block_coverage
// texture.onset_alignment_excess; with a track index, only the pairs that track leads and their mean.
MetricDetailsPart alignmentDetails(const Composition& c, const std::optional<std::size_t>& track);
MetricDetailsPart gridDetails(const Composition& c, const RhythmSettings& s);        // groove.complementary_coverage

}  // namespace mg::analysis::detail
