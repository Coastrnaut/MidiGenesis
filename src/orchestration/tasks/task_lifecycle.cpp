// Task lifecycle (MG-357). See include/midigenesis/orchestration/task_lifecycle.h and
// specs/357-mg-357-task-lifecycle/contracts/task-lifecycle.md.
#include "midigenesis/orchestration/task_lifecycle.h"

#include "midigenesis/orchestration/role.h"

namespace mg::orch {

namespace {
using S = TaskState;
constexpr bool U = true, N = false;

// Contract order. Columns: from, to, move, user, system, agent.
const std::vector<AllowedTransition>& table() {
    static const std::vector<AllowedTransition> t = {
        {S::Queued, S::Ready, "prerequisites_met", N, U, N},
        {S::Queued, S::Cancelled, "cancel", U, U, N},
        {S::Ready, S::Running, "start", N, U, U},
        {S::Ready, S::Queued, "requeue", U, U, N},
        {S::Ready, S::Cancelled, "cancel", U, U, N},
        {S::Running, S::WaitingApproval, "submit_for_review", N, U, U},
        {S::Running, S::Succeeded, "complete", N, U, U},
        {S::Running, S::Failed, "fail", N, U, U},
        {S::Running, S::Interrupted, "interrupt", N, U, N},
        {S::Running, S::Uncertain, "mark_uncertain", N, U, N},
        {S::Running, S::Cancelled, "cancel", U, U, N},
        {S::WaitingApproval, S::Succeeded, "approve", U, N, N},
        {S::WaitingApproval, S::Failed, "reject", U, N, N},
        {S::WaitingApproval, S::Queued, "revise", U, N, N},
        {S::WaitingApproval, S::Cancelled, "cancel", U, U, N},
        {S::Failed, S::Queued, "retry", U, N, N},
        {S::Failed, S::Cancelled, "cancel", U, U, N},
        {S::Interrupted, S::Queued, "resume", U, N, N},
        {S::Interrupted, S::Cancelled, "cancel", U, U, N},
        {S::Uncertain, S::Queued, "retry_uncertain", U, N, N},
        {S::Uncertain, S::Failed, "resolve_failed", U, N, N},
        {S::Uncertain, S::WaitingApproval, "reconcile", N, U, N},
        {S::Uncertain, S::Cancelled, "cancel", U, U, N},
    };
    return t;
}

Error fail(const char* code, std::string message) { return Error{code, std::move(message)}; }

std::string pairText(TaskState from, TaskState to) {
    return std::string(taskStateName(from)) + " -> " + std::string(taskStateName(to));
}
}  // namespace

const std::array<TaskState, kTaskStateCount>& allTaskStates() {
    static const std::array<TaskState, kTaskStateCount> all = {S::Queued,    S::Ready,     S::Running,     S::WaitingApproval, S::Succeeded,
                                                               S::Failed,    S::Cancelled, S::Interrupted, S::Uncertain};
    return all;
}

std::string_view taskStateName(TaskState s) {
    switch (s) {
        case S::Queued: return "queued";
        case S::Ready: return "ready";
        case S::Running: return "running";
        case S::WaitingApproval: return "waiting_approval";
        case S::Succeeded: return "succeeded";
        case S::Failed: return "failed";
        case S::Cancelled: return "cancelled";
        case S::Interrupted: return "interrupted";
        case S::Uncertain: return "uncertain";
    }
    return "queued";
}

std::optional<TaskState> taskStateFromName(std::string_view name) {
    for (auto s : allTaskStates())
        if (taskStateName(s) == name) return s;
    return std::nullopt;
}

bool isFinalTaskState(TaskState s) { return s == S::Succeeded || s == S::Cancelled; }

std::string TaskActor::label() const {
    switch (kind) {
        case TaskActorKind::User: return "user";
        case TaskActorKind::System: return "system";
        case TaskActorKind::Agent: return "agent:" + role;
    }
    return "user";
}

Result<TaskActor> parseTaskActor(std::string_view label) {
    if (label == "user") return TaskActor::user();
    if (label == "system") return TaskActor::systemActor();
    constexpr std::string_view prefix = "agent:";
    if (label.substr(0, prefix.size()) == prefix) {
        const std::string_view role = label.substr(prefix.size());
        if (!role.empty() && findRoleProfile(role)) return TaskActor::agent(std::string(role));
        return fail("orch.task.actor_label", "agent role '" + std::string(role) + "' is not a built-in role profile");
    }
    return fail("orch.task.actor_label", "actor must be user, system or agent:<role>");
}

const std::vector<AllowedTransition>& taskTransitionTable() { return table(); }

const AllowedTransition* findTaskTransition(TaskState from, TaskState to) {
    for (const auto& t : table())
        if (t.from == from && t.to == to) return &t;
    return nullptr;
}

Status checkTaskTransition(TaskState from, TaskState to, const TaskActor& actor) {
    const AllowedTransition* t = findTaskTransition(from, to);
    if (!t) {
        std::string why = isFinalTaskState(from) ? " (" + std::string(taskStateName(from)) + " is final)" : std::string();
        return fail("orch.task.transition", "task move " + pairText(from, to) + " is not allowed" + why);
    }
    if (actor.kind == TaskActorKind::Agent && !findRoleProfile(actor.role))
        return fail("orch.task.actor_label", "agent role '" + actor.role + "' is not a built-in role profile");
    const bool permitted = (actor.kind == TaskActorKind::User && t->user) || (actor.kind == TaskActorKind::System && t->system) ||
                           (actor.kind == TaskActorKind::Agent && t->agent);
    if (!permitted)
        return fail("orch.task.actor", "'" + std::string(t->move) + "' (" + pairText(from, to) + ") may not be done by " + actor.label());
    return okStatus();
}

Status checkTransitionReason(std::string_view reason) {
    if (reason.size() > kMaxTransitionReasonBytes) return fail("orch.task.reason", "reason exceeds 2000 bytes");
    for (unsigned char c : reason)
        if ((c < 0x20 && c != '\t') || c == 0x7f) return fail("orch.task.reason", "reason contains control characters");
    return okStatus();
}

Result<TaskTransition> makeTaskTransition(const ws::TaskId& task, std::uint32_t sequence, TaskState from, TaskState to,
                                          const TaskActor& actor, std::string reason) {
    if (task.isNull()) return fail("orch.task.task", "a transition needs a task id");
    if (sequence == 0) return fail("orch.task.sequence", "transition sequences start at 1");
    if (auto s = checkTaskTransition(from, to, actor); !s.ok()) return s.error();
    if (auto s = checkTransitionReason(reason); !s.ok()) return s.error();
    return TaskTransition{task, sequence, from, to, actor.label(), std::move(reason)};
}

std::optional<TaskState> restartTarget(TaskState s, bool dispatchMayHaveBeenSent) {
    if (s != S::Running) return std::nullopt;
    return dispatchMayHaveBeenSent ? S::Uncertain : S::Interrupted;
}

Result<TaskState> replayTaskHistory(const ws::TaskId& task, const std::vector<TaskTransition>& history) {
    TaskState cur = S::Queued;
    std::uint32_t expected = 1;
    for (const auto& r : history) {
        const std::string at = "record " + std::to_string(expected) + ": ";
        if (r.task != task) return fail("orch.task.history", at + "belongs to another task");
        if (r.sequence != expected) return fail("orch.task.history", at + "sequence " + std::to_string(r.sequence) + " out of order");
        if (r.from != cur) return fail("orch.task.history", at + "starts from " + std::string(taskStateName(r.from)) + ", task was " +
                                                                 std::string(taskStateName(cur)));
        auto actor = parseTaskActor(r.actor);
        if (!actor.ok()) return fail("orch.task.history", at + actor.error().message);
        if (auto s = checkTaskTransition(r.from, r.to, actor.value()); !s.ok()) return fail("orch.task.history", at + s.error().message);
        if (auto s = checkTransitionReason(r.reason); !s.ok()) return fail("orch.task.history", at + s.error().message);
        cur = r.to;
        ++expected;
    }
    return cur;
}

std::string_view workspaceStatusOf(TaskState s) {
    switch (s) {
        case S::Queued:
        case S::Ready: return "queued";
        case S::Running: return "running";
        case S::WaitingApproval: return "waiting_review";
        case S::Succeeded: return "approved";
        case S::Failed: return "failed";
        case S::Cancelled: return "cancelled";
        case S::Interrupted: return "interrupted";
        case S::Uncertain: return "uncertain";
    }
    return "queued";
}

std::optional<WorkspaceStatusMapping> taskStateFromWorkspaceStatus(std::string_view status) {
    if (status == "queued") return WorkspaceStatusMapping{S::Queued, {}};
    if (status == "running") return WorkspaceStatusMapping{S::Running, {}};
    if (status == "waiting_review") return WorkspaceStatusMapping{S::WaitingApproval, {}};
    if (status == "approved") return WorkspaceStatusMapping{S::Succeeded, {}};
    if (status == "rejected") return WorkspaceStatusMapping{S::Failed, "rejected"};
    if (status == "failed") return WorkspaceStatusMapping{S::Failed, {}};
    if (status == "interrupted") return WorkspaceStatusMapping{S::Interrupted, {}};
    if (status == "uncertain") return WorkspaceStatusMapping{S::Uncertain, {}};
    if (status == "cancelled") return WorkspaceStatusMapping{S::Cancelled, {}};
    if (status == "skipped") return WorkspaceStatusMapping{S::Cancelled, "skipped"};
    return std::nullopt;
}

Json taskTransitionTableToJson() {
    Json j = Json::object();
    j["schema"] = Json(kTaskLifecycleSchema);
    Json states = Json::array(), finals = Json::array(), transitions = Json::array();
    for (auto s : allTaskStates()) {
        states.push(Json(taskStateName(s)));
        if (isFinalTaskState(s)) finals.push(Json(taskStateName(s)));
    }
    for (const auto& t : table()) {
        Json row = Json::object();
        row["from"] = Json(taskStateName(t.from));
        row["to"] = Json(taskStateName(t.to));
        row["move"] = Json(t.move);
        Json actors = Json::array();
        if (t.user) actors.push(Json("user"));
        if (t.system) actors.push(Json("system"));
        if (t.agent) actors.push(Json("agent"));
        row["actors"] = actors;
        transitions.push(row);
    }
    j["states"] = states;
    j["final"] = finals;
    j["transitions"] = transitions;
    return j;
}

Json taskTransitionToJson(const TaskTransition& t) {
    Json j = Json::object();
    j["task"] = Json(t.task.str());
    j["sequence"] = Json(static_cast<std::int64_t>(t.sequence));
    j["from"] = Json(taskStateName(t.from));
    j["to"] = Json(taskStateName(t.to));
    j["actor"] = Json(t.actor);
    j["reason"] = Json(t.reason);
    return j;
}

}  // namespace mg::orch
