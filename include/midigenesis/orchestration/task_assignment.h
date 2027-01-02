#pragma once
// Task assignment (MG-360). Contract: specs/360-mg-360-task-assignment/contracts/task-assignment.md.
// Every orchestration task carries one current assignment - role, provider profile (offline or an opaque MG-483
// "pp_" id, never a credential), musical scope (region and tracks), base revision, task-level intent constraints and
// seed - with an attributable, versioned history (actor, reason, time). Session creation records version 1;
// reassignment is allowed only for tasks that have not produced or started producing an outcome (queued, ready,
// failed, interrupted, cancelled), is checked against the expected version, and is stored as an append-only
// task.assignment event plus the task-row mirror in one transaction. It never writes a revision or moves a branch
// head: assignment cannot change the approved score. Part of mg_core: no Qt, no network, no provider.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/task_dag.h"
#include "midigenesis/orchestration/task_lifecycle.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/store.h"

namespace mg::orch {

inline constexpr std::size_t kMaxScopeTracks = 64;
inline constexpr std::size_t kMaxTrackNameBytes = 64;
inline constexpr std::size_t kMaxTaskConstraints = 32;
inline constexpr std::size_t kMaxBaseHistorySteps = 1000;
inline constexpr const char* kOfflineProfile = "offline";

struct TaskScope {
    TaskRegion region;                // whole song or a section's bars
    std::vector<std::string> tracks;  // empty = every track of the region
    bool operator==(const TaskScope&) const = default;
};

struct TaskAssignment {
    std::string role;                             // a built-in role profile id
    std::string providerProfile = kOfflineProfile;  // "offline" or "pp_" + 16 lowercase hex
    TaskScope scope;
    ws::RevisionId baseRevision;
    std::vector<IntentConstraint> constraints;    // task-level only, never written to the song
    std::int64_t seed = 0;
    bool operator==(const TaskAssignment&) const = default;
};

struct AssignmentRecord {
    ws::TaskId task;
    std::uint32_t version = 0;  // 1, 2, ...
    TaskAssignment assignment;
    std::string actor;   // "user" | "system"
    std::string reason;  // <= 2000 bytes
    ws::UtcTime at;
};

// "offline" or "pp_" followed by exactly 16 lowercase hex digits.
bool isValidProviderProfileId(std::string_view id);
// Field rules without the store: orch.assign.role, orch.assign.profile, orch.assign.role_offline_only,
// orch.assign.scope, orch.assign.constraints, orch.assign.base (null id).
Status validateAssignment(const TaskAssignment& a);
// {"role","providerProfile","scope":{"region":{...},"tracks":[...]},"baseRevision","constraints":[...],"seed"}
Json assignmentToJson(const TaskAssignment& a);
Result<TaskAssignment> assignmentFromJson(const Json& j);  // orch.assign.json + validateAssignment errors
// The default (version 1) assignment of a planned task.
TaskAssignment initialAssignment(const PlannedTask& t, const ws::RevisionId& base, std::int64_t seed);
// True for queued, ready, failed, interrupted and cancelled.
bool reassignableState(TaskState s);

class AssignmentService {
public:
    using Clock = std::function<ws::UtcTime()>;
    explicit AssignmentService(ws::WorkspaceStore& store, ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});

    // Errors: orch.session.not_found, orch.session.corrupt, ws.store.*.
    Result<AssignmentRecord> current(const ws::TaskId& task);
    Result<std::vector<AssignmentRecord>> history(const ws::TaskId& task);  // version order

    // Errors: orch.assign.actor, orch.assign.state, orch.assign.stale, orch.assign.base, orch.assign.scope (also: the
    // system may not widen a scope beyond the planned region), validateAssignment errors, orch.task.reason,
    // orch.session.not_found, orch.session.closed, ws.store.*. An identical assignment stores nothing and returns
    // the current record.
    Result<AssignmentRecord> reassign(const ws::TaskId& task, std::uint32_t expectedVersion, TaskAssignment next, const TaskActor& actor,
                                      std::string reason);
    // MG-4854: the same checked change written into a transaction the caller owns and commits. The version is still
    // `expectedVersion` when the assignment was identical and nothing was written.
    Result<AssignmentRecord> reassignIn(ws::StoreTransaction& tx, const ws::TaskId& task, std::uint32_t expectedVersion, TaskAssignment next,
                                        const TaskActor& actor, std::string reason);

private:
    ws::WorkspaceStore* store_;
    ws::IdGenerator* ids_;
    Clock clock_;
};

// Shared with the session service (MG-359): the event and task-row mirror of one assignment version.
ws::EventRecord assignmentEvent(ws::IdGenerator& ids, const ws::TaskId& task, std::uint32_t version, const TaskAssignment& a,
                                const std::string& actor, const std::string& reason, ws::UtcTime at);
void mirrorAssignment(ws::TaskRecord& row, const TaskAssignment& a);
// Replays task.assignment events (oldest first). Empty when none were recorded.
Result<std::vector<AssignmentRecord>> assignmentHistoryFrom(const ws::TaskId& task, const std::vector<ws::EventRecord>& events);

}  // namespace mg::orch
