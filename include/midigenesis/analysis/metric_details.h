#pragma once
// MG-2997: read-only details of four metrics, one per review ask: which tracks, roles and chord events a harmony value
// rests on (harmony.chord_tone_duration), the repeated blocks and the 256-bar cap (form.repeated_block_coverage), the
// signed per-pair values with the selected track and the bar span (texture.onset_alignment_excess), and how much of the
// song a grid statistic sampled (groove.complementary_coverage). Each detail runs the metric's own computation in its
// family file, and a parity guard refuses any result whose raw, value or unknown flag differs from the registry's value
// for the same song, so the details never show another number than `analyze --all`. Nothing is written; no metric value,
// registry row or CHART input changes. Qt-free, offline.
// Contract: specs/2997-mg-2997-cap-evaluation-metrics-metric-details-eng/contracts/metrics-details.md.
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kMetricDetailsSchema = "mg.metric.details/1";

// The four ids with details, in this order.
const std::vector<std::string>& detailedMetricIds();

// The display name of a track: its name, or "Track N" (N = 1-based track index) when the name is empty.
std::string detailsTrackName(const Composition& c, std::size_t index);

// mg.metric.details/1 {schema, metric, raw, value, unknown_reason, <family section>} of one metric of `c`.
// Refusals: analysis.details.unknown_metric (an id without details; the message lists the four ids),
// analysis.details.track (a track name that is not in the song, listing the names, or a track given for a metric other
// than texture.onset_alignment_excess), analysis.details.parity (the details' raw, value or unknown flag differ from
// the registry's value; a guard that is never expected to fire).
Result<Json> metricDetails(const Composition& c, std::string_view id, const std::optional<std::string>& track = std::nullopt);

// The parity guard of metricDetails: ok when `details` (raw, value, unknown_reason) equals `registry` exactly (raw and
// value null when the registry value is unknown); otherwise analysis.details.parity naming the field.
Status checkMetricDetailsParity(const Json& details, const MetricValue& registry);

}  // namespace mg::analysis
