// MG-2309 test-first stub: no comparison yet.
#include "midigenesis/analysis/seed_plan_distance.h"

namespace mg::analysis {
Result<Json> seedPlanDistanceJson(const std::vector<PlanSongs>&) { return Result<Json>::fail("analysis.seeds.compare", "not built yet"); }
}  // namespace mg::analysis
