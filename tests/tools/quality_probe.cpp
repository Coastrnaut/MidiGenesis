// MG-291 Qt-free probe for the quality release gate (links mg_core only, no Qt, no network): prints the counts the
// gate cannot read from test output, so `mg_repo_check quality-gate` never parses source code.
//   {"metrics": <registered unique metric ids>, "role_profiles": <built-in role profiles>}
//   quality_probe: OK
#include "mg_test_main.h"
#include <cstdio>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/orchestration/role.h"

MG_TEST_MAIN(quality_probe) {
    const auto metrics = mg::analysis::metricCount();
    const auto roles = mg::orch::builtinRoleProfiles().size();
    std::printf("{\"metrics\": %zu, \"role_profiles\": %zu}\n", metrics, roles);
    if (metrics == 0 || roles == 0) {
        std::printf("quality_probe: FAIL empty registry\n");
        return 1;
    }
    std::printf("quality_probe: OK\n");
    return 0;
}
