// MG-2997 test-first stub: no details yet.
#include "midigenesis/analysis/metric_details.h"

namespace mg::analysis {
const std::vector<std::string>& detailedMetricIds() { static const std::vector<std::string> ids; return ids; }
std::string detailsTrackName(const Composition&, std::size_t) { return {}; }
Result<Json> metricDetails(const Composition&, std::string_view, const std::optional<std::string>&) { return Result<Json>::fail("analysis.details.unknown_metric", "not built yet"); }
Status checkMetricDetailsParity(const Json&, const MetricValue&) { return okStatus(); }
}  // namespace mg::analysis
