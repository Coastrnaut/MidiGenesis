#pragma once
// Orchestration sessions (MG-359). Contract: specs/359-mg-359-session-lifecycle/contracts/session-service.md.
// A song session (configuration, mode, target branch, stage, status, brief) and its planned tasks (MG-358 DAG) live in
// the workspace store's MG-319 records: sessions, tasks, task_dependencies, events and brief blobs. Every change is
// one store transaction; task moves follow the MG-357 lifecycle, are checked against the state and transition count
// the caller saw (stale moves are refused), and are written with the tasks.status projection and an append-only
// task.transition event whose replay is the exact state. Loading reconstructs a session from durable records only;
// recovery after a restart applies the MG-357 restart rule as recorded system transitions. Nothing here holds a
// provider or a network handle: loading and recovery never send, queue or start work (autocreator.md section 5, "no
// automatic network on reopen"). Part of mg_core: no Qt, no network, no filesystem.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/task_assignment.h"
#include "midigenesis/orchestration/task_dag.h"
#include "midigenesis/orchestration/task_lifecycle.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/store.h"

namespace mg::orch {

inline constexpr const char* kSessionPolicySchema = "mg.session/1";
inline constexpr const char* kTaskPlanSchema = "mg.task.plan/1";
inline constexpr std::size_t kMaxBriefBytes = 16384;

enum class DurableSessionStage { Plan, Foundation, Sections, Arrangement, Review, Approval, Done };
std::string_view durableSessionStageName(DurableSessionStage s);  // plan | foundation | sections | arrangement | review | approval | done
std::optional<DurableSessionStage> durableSessionStageFromName(std::string_view name);

struct DurableSessionConfig {
    ws::SessionMode mode = ws::SessionMode::Guided;
    std::string branch;  // branch name or "brn_" id
    std::string brief;   // the user's musical brief, <= 16 KiB, stored locally as a brief blob
    int checkpointSeconds = 10;  // 1..3600
    int maxRevisionRounds = 2;   // 0..10
    std::uint64_t seed = 1;
    DurableSessionStage stage = DurableSessionStage::Plan;
};

struct SessionTaskView {
    ws::TaskRecord record;
    std::string key;
    TaskKind kind = TaskKind::Form;
    TaskRegion region;
    int queue = 0;
    TaskState state = TaskState::Queued;
    std::vector<std::string> prerequisites;  // plan keys
    bool dispatchIntent = false;             // running and a dispatch may have been sent
    std::vector<TaskTransition> history;
    TaskAssignment assignment;           // MG-360: current assignment
    std::uint32_t assignmentVersion = 0;  // MG-360: 1, 2, ...
    std::uint32_t transitionCount() const { return static_cast<std::uint32_t>(history.size()); }
};

struct SessionView {
    ws::WorkspaceSessionRecord record;
    DurableSessionStage stage = DurableSessionStage::Plan;
    int checkpointSeconds = 10;
    int maxRevisionRounds = 2;
    std::uint64_t seed = 1;
    std::string brief;
    std::vector<SessionTaskView> tasks;  // queue order
    TaskGraph graph;
    const SessionTaskView* task(std::string_view key) const;
    const SessionTaskView* task(const ws::TaskId& id) const;
};

struct RecoveryReport {
    std::vector<std::pair<ws::TaskId, TaskState>> moved;  // running tasks and their new state
    bool sessionInterrupted = false;
    bool stored = true;  // false on a read-only workspace: what recovery would record, nothing written
};

class SessionService {
public:
    using Clock = std::function<ws::UtcTime()>;
    // The store must outlive the service.
    explicit SessionService(ws::WorkspaceStore& store, ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});

    // One transaction: brief blob, session row, every planned task (queue = topological order, all queued, base
    // revision = branch head), dependencies and a session.created event. Errors: orch.session.config,
    // orch.session.branch, orch.session.actor (agents cannot create sessions), ws.store.*.
    Result<SessionView> create(const DurableSessionConfig& config, const TaskGraph& plan, const TaskActor& actor);
    // MG-4871: the same records written into a transaction the caller owns (and commits), e.g. the person's approval of a
    // proposed plan, so the plan, the session and the approval are stored together. Returns the new session's id.
    Result<ws::SessionId> createIn(ws::StoreTransaction& tx, const DurableSessionConfig& config, const TaskGraph& plan, const TaskActor& actor);
    // MG-2582: appends one planned task (queued, last in the queue, base revision = branch head) to an active session, with
    // a session.task_added event, in one transaction. The plan changes, so an earlier plan approval no longer covers it.
    // Errors: orch.session.actor, orch.session.not_found, orch.session.closed (not active), orch.dag.*, ws.store.*.
    Result<ws::TaskId> addTask(const ws::SessionId& session, const PlannedTask& task, std::uint64_t seed, const TaskActor& actor);
    // Reconstructs from durable records. Errors: orch.session.not_found, orch.session.corrupt, ws.store.*.
    Result<SessionView> load(const ws::SessionId& id);
    Result<std::vector<ws::WorkspaceSessionRecord>> list();

    // Errors: orch.session.not_found, orch.session.stale, orch.session.closed, orch.session.paused, orch.task.*, ws.store.*.
    // MG-561: `alsoInTransaction` (optional) writes further records in the same store transaction as the move, before the
    // commit (e.g. the person's decision record), so both are stored together or not at all; its error aborts the move.
    Result<TaskTransition> transition(const ws::TaskId& task, TaskState expectedFrom, std::uint32_t expectedCount, TaskState to,
                                      const TaskActor& actor, std::string reason,
                                      const std::function<Status(ws::StoreTransaction&)>& alsoInTransaction = {});
    // MG-561: the same checked move written into a transaction the caller owns (and commits), e.g. inside the person's
    // compare-and-commit of an approved version, so version, task move and decision are stored together.
    Result<TaskTransition> transitionIn(ws::StoreTransaction& tx, const ws::TaskId& task, TaskState expectedFrom, std::uint32_t expectedCount,
                                        TaskState to, const TaskActor& actor, std::string reason);
    // Records, before handing work to a provider, that a request may be sent. Errors: orch.session.dispatch (task not
    // running), orch.session.stale, ws.store.*.
    Status markDispatchIntent(const ws::TaskId& task, std::uint32_t expectedCount);

    Status setStage(const ws::SessionId& id, DurableSessionStage stage, const TaskActor& actor);      // orch.session.stage / actor
    Status setMode(const ws::SessionId& id, ws::SessionMode mode, const TaskActor& actor);     // user only; main needs guided
    // MG-4854: setMode written into a transaction the caller owns and commits.
    Status setModeIn(ws::StoreTransaction& tx, const ws::SessionId& id, ws::SessionMode mode, const TaskActor& actor);
    Status pause(const ws::SessionId& id, const TaskActor& actor);                             // user only, from active
    Status resume(const ws::SessionId& id, const TaskActor& actor);                            // user only, from paused/interrupted
    Status cancel(const ws::SessionId& id, const TaskActor& actor, std::string reason);        // user or system
    Status complete(const ws::SessionId& id, const TaskActor& actor);                          // every task final

    // MG-357 restart rule for every running task (uncertain when its dispatch intent is recorded), as system
    // transitions with a restart reason; an active or paused session becomes interrupted when anything moved.
    // Idempotent. Never dispatches. On a read-only workspace the report is computed and nothing is stored (stored=false).
    Result<RecoveryReport> recoverAfterRestart(const ws::SessionId& id);

private:
    ws::UtcTime now() const;
    ws::WorkspaceStore* store_;
    ws::IdGenerator* ids_;
    Clock clock_;
};

// MG-4854: commits a decision written in several steps whose last event is `event` of `subject`. A store can report a failure although
// the commit was stored: the event is then read back, and the decision counts as stored when it is there.
Status commitDecision(std::unique_ptr<ws::StoreTransaction> tx, ws::WorkspaceStore& store, const ws::EventId& event, const std::string& subject);

// Shared with the assignment layer (MG-360): reconstructs a session from an open reader or transaction.
Result<SessionView> loadSessionFrom(ws::StoreReader& reader, const ws::SessionId& id);

}  // namespace mg::orch
