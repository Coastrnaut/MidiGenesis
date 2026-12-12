#pragma once
// Role-task schedule (MG-1259; contract specs/1259-mg-1259-role-task-schedule-with-declared-scopes-and-merge-order/
// contracts/role-schedule.md). Before any parallel role call, each role task declares the tracks and bars it may write
// and a merge position. Two tasks whose tracks (empty = every track) and bars intersect are refused before any work,
// with a message naming both roles, the shared tracks and the bars. Accepted batches run through the MG-373 parallel
// batch with the jobs in merge order and each job limited to its declared scope (a result outside it is quarantined).
// The schedule card lists the tasks in merge order for the person. Part of mg_core: no Qt, no network.
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/parallel_roles.h"

namespace mg::orch {

struct RoleScheduleEntry {
    std::string key;                  // the plan key of the role task (matches RoleJob::key)
    std::string role;                 // the role profile that writes the scope
    std::vector<std::string> tracks;  // track names; empty = every track
    int firstBar = 1;                 // 1-based inclusive
    int lastBar = 1;
    int mergePosition = 1;            // 1..n, unique
};

struct RoleSchedule {
    std::vector<RoleScheduleEntry> entries;
};

// Pure. First failure in order: orch.schedule.duplicate, orch.schedule.scope, orch.schedule.merge_order,
// orch.schedule.overlap.
Status validateRoleSchedule(const RoleSchedule& schedule);

// validateRoleSchedule, then orch.schedule.unscheduled (a job without an entry or an entry without a job), all before
// any job work; then runParallelBatch with the jobs sorted by merge position and scoped to their entries.
Result<BatchReport> runScheduledBatch(ws::WorkspaceService& service, ws::IdGenerator& ids, const TaskGraph& plan,
                                      const ws::Snapshot& base, const RoleSchedule& schedule, std::vector<RoleJob> jobs,
                                      SharedBudget& budget, const ParallelOptions& options = {});

// "<pos>. <role>: <tracks joined by ", " | all tracks>, bars <a>-<b>" in merge order.
std::vector<std::string> roleScheduleCard(const RoleSchedule& schedule);
// [{"position","key","role","tracks","first_bar","last_bar"}] in merge order.
Json roleScheduleCardJson(const RoleSchedule& schedule);

}  // namespace mg::orch
