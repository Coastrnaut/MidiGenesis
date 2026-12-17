// F16 (MG-3623): explanation fields of `suggest --json` (melody sources, unknown reasons, measured counts).
#pragma once
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/core/json.h"

namespace mg::cli {
// Adds midi.melody, midi.unknown, midi.explanations and chart.unknown to a suggest report.
void addTermExplanations(Json& out, const Composition& imported, const std::string& leadTrack,
                         const std::vector<analysis::MetricResult>& measured, const Json& chartReport);
}  // namespace mg::cli
