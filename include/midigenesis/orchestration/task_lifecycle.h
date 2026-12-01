#pragma once
// Task lifecycle (MG-357). Contract: specs/357-mg-357-task-lifecycle/contracts/task-lifecycle.md.
// The nine states of a durable orchestration task and the only moves allowed between them, each with the actors that
// may make it. Approve, reject, revise, retry, resume and the two decisions on an uncertain request are the user's
// alone (autocreator.md sections 5 and 6: explicit approval, explicit retry authorization, no automatic network on
// reopen). After a crash a running task becomes interrupted, or uncertain when a provider request may already have
// been sent. Accepted moves become transition records whose history can be replayed and checked. States project onto
// the MG-319 workspace `tasks.status` vocabulary. Pure and deterministic: persistence is MG-359. Part of mg_core: no
// Qt, no network, no storage.
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/ids.h"

namespace mg::orch {

enum class TaskState { Queued, Ready, Running, WaitingApproval, Succeeded, Failed, Cancelled, Interrupted, Uncertain };
inline constexpr std::size_t kTaskStateCount = 9;
inline constexpr const char* kTaskLifecycleSchema = "mg.task.lifecycle/1";
inline constexpr std::size_t kMaxTransitionReasonBytes = 2000;

// In declaration order.
const std::array<TaskState, kTaskStateCount>& allTaskStates();
// queued | ready | running | waiting_approval | succeeded | failed | cancelled | interrupted | uncertain
std::string_view taskStateName(TaskState s);
std::optional<TaskState> taskStateFromName(std::string_view name);
// succeeded and cancelled: no move leaves them.
bool isFinalTaskState(TaskState s);

enum class TaskActorKind { User, System, Agent };
struct TaskActor {
    TaskActorKind kind = TaskActorKind::User;
    std::string role;  // Agent only: one of the 20 built-in role profiles
    std::string label() const;  // "user" | "system" | "agent:<role>"
    static TaskActor user() { return {TaskActorKind::User, {}}; }
    static TaskActor systemActor() { return {TaskActorKind::System, {}}; }
    static TaskActor agent(std::string role) { return {TaskActorKind::Agent, std::move(role)}; }
};
// Error orch.task.actor_label: not one of the three forms, or an agent role that is not a built-in role profile.
Result<TaskActor> parseTaskActor(std::string_view label);

struct AllowedTransition {
    TaskState from = TaskState::Queued;
    TaskState to = TaskState::Queued;
    std::string_view move;  // e.g. "approve"
    bool user = false, system = false, agent = false;
};
// The 23 allowed moves, in contract order.
const std::vector<AllowedTransition>& taskTransitionTable();
const AllowedTransition* findTaskTransition(TaskState from, TaskState to);  // null when not allowed
// Errors: orch.task.transition (pair not in the table, including self-moves and moves out of a final state),
// orch.task.actor_label (malformed actor), orch.task.actor (actor not permitted for this move).
Status checkTaskTransition(TaskState from, TaskState to, const TaskActor& actor);
// At most 2000 bytes, no control characters other than tab (orch.task.reason).
Status checkTransitionReason(std::string_view reason);

struct TaskTransition {
    ws::TaskId task;
    std::uint32_t sequence = 0;  // 1, 2, ... per task
    TaskState from = TaskState::Queued;
    TaskState to = TaskState::Queued;
    std::string actor;  // TaskActor::label()
    std::string reason;
    bool operator==(const TaskTransition&) const = default;
};
// Errors: orch.task.sequence (0), orch.task.task (null id), checkTaskTransition and checkTransitionReason errors.
Result<TaskTransition> makeTaskTransition(const ws::TaskId& task, std::uint32_t sequence, TaskState from, TaskState to,
                                          const TaskActor& actor, std::string reason);

// Restart rule: Running -> Interrupted, or Uncertain when a dispatch may have been sent; nullopt for every other state.
// The caller records the move with TaskActor::systemActor(). Never produces a move that dispatches work.
std::optional<TaskState> restartTarget(TaskState s, bool dispatchMayHaveBeenSent);

// Replays a task's history from Queued and returns the final state (Queued for an empty history). Error
// orch.task.history: another task's record, sequence not 1, 2, ..., `from` not the previous `to`, a pair outside the
// table, an unparseable or non-permitted actor, or an invalid reason.
Result<TaskState> replayTaskHistory(const ws::TaskId& task, const std::vector<TaskTransition>& history);

// Projection onto MG-319 tasks.status: queued, ready -> queued; waiting_approval -> waiting_review; succeeded ->
// approved; the others keep their names.
std::string_view workspaceStatusOf(TaskState s);
struct WorkspaceStatusMapping {
    TaskState state = TaskState::Queued;
    std::string_view reason;  // "rejected" / "skipped" for those legacy values, else empty
};
// Reverse mapping of the ten MG-319 statuses (queued -> Queued: ready is never inferred); nullopt for anything else.
std::optional<WorkspaceStatusMapping> taskStateFromWorkspaceStatus(std::string_view status);

// {"schema":"mg.task.lifecycle/1","states":[...],"final":[...],"transitions":[{"from","to","move","actors":[...]}]}
Json taskTransitionTableToJson();
// {"actor","from","reason","sequence","task","to"}
Json taskTransitionToJson(const TaskTransition& t);

}  // namespace mg::orch
