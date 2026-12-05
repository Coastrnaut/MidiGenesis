// MG-667 (R6-005) registry-wide metric report engine (stub: tests first).
#include "midigenesis/analysis/registry_report.h"

namespace mg::analysis {

RegistryReport registryReport(const Composition&) { return {}; }
Json registryReportToJson(const RegistryReport&) { return Json::object(); }
SeedMetricStats summarizeSeedValues(const std::vector<std::optional<double>>&, const BootstrapSettings&) { return {}; }
Result<SeedVariance> seedVariance(const SeedRealise&, int, const BootstrapSettings&) { return SeedVariance{}; }
Json seedVarianceToJson(const SeedVariance&) { return Json::object(); }

}  // namespace mg::analysis
