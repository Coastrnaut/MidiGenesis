#pragma once
// MG-1248..MG-1253 literature family: descriptors taken from published symbolic-music measures (onset chord-tone
// ratio, melodic anchoring index, structureness indicator, cross-track beat synchronisation and dispersion, measured
// swing ratio, exact section repeat share). Declared in its own internal header so the seam-frozen metric_families.h stays byte-identical.
#include <vector>

#include "midigenesis/analysis/metric_registry.h"

namespace mg::analysis::detail {

std::vector<MetricSpec> literatureSpecs();
std::vector<MetricValue> computeLiteratureMetrics(const Composition& c);

}  // namespace mg::analysis::detail
