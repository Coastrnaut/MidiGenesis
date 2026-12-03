// Compile check: the orchestration headers can be included in one translation unit. The MG-218 coordinator and the
// MG-359 durable session service once both declared orch::SessionStage, sessionStageName and SessionConfig (C2011);
// the durable-session types are now DurableSessionStage, durableSessionStageName and DurableSessionConfig.
#include "mg_test_main.h"
#include <cstdio>
#include <type_traits>

#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/conflict_resolution.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/dependency_invalidation.h"
#include "midigenesis/orchestration/edit_sync.h"
#include "midigenesis/orchestration/full_song_workflow.h"  // MG-466: parallel_roles.h coexists with coordinator.h
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/orchestration/footprint.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/orchestration/role_context.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/task_assignment.h"
#include "midigenesis/orchestration/task_dag.h"
#include "midigenesis/orchestration/task_lifecycle.h"

using namespace mg::orch;

static_assert(!std::is_same_v<SessionStage, DurableSessionStage>, "coordinator and durable session stages are distinct types");
static_assert(!std::is_same_v<SessionConfig, DurableSessionConfig>, "coordinator and durable session configs are distinct types");

MG_TEST_MAIN(orchestration_headers_check) {
    int failures = 0;
    if (sessionStageName(SessionStage::Plan) != "plan") ++failures;
    if (durableSessionStageName(DurableSessionStage::Plan) != "plan") ++failures;
    if (durableSessionStageFromName("approval") != DurableSessionStage::Approval) ++failures;
    const DurableSessionConfig durable;
    const SessionConfig coordinator;
    if (durable.stage != DurableSessionStage::Plan) ++failures;
    if (validateSessionConfig(coordinator).has_value()) ++failures;  // the default coordinator configuration is valid
    if (failures != 0) {
        std::printf("orchestration_headers_check: FAIL (%d)\n", failures);
        return 1;
    }
    std::printf("orchestration_headers_check: OK\n");
    return 0;
}
