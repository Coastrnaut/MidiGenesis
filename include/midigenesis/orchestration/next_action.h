#pragma once
// Task next action (MG-460). Contract: specs/460-mg-460-task-next-action/contracts/next-action.md.
// What the person or the run does next in a durable song session, and why the other unfinished tasks wait - derived
// only from durable records: the MG-358 task graph and the MG-357 task states, the session status and run controls
// (MG-459), plan and milestone decisions (MG-367/368) and the requests waiting for the person's decision (MG-341). The
// result names one next action (a person's decision, or the next task the run may start), every blocked task with the
// exact prerequisites it waits for and their states, and actual counts (done / unfinished / total). It never reports an
// estimated time or a percentage, never starts anything and never writes. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

enum class NextActionKind {
    Done,             // every task final
    Closed,           // session cancelled or completed
    DecideRequest,    // a request of the session waits for the person's retry/abandon decision
    Resume,           // paused, interrupted or reopened: the person resumes
    ApprovePlan,      // guided/collaborative plan not approved
    DefineMilestones, // collaborative without milestones
    StartRun,         // the person starts the run
    ReviewCandidate,  // a task waits for the person's approval
    DecideUncertain,  // a task's request may have been sent; the person decides
    RetryFailed,      // a failed task: retry or cancel
    ApproveMilestone, // collaborative: a milestone's tasks are final, its approval is due
    RunTask,          // the next ready task the run may start
    WaitRunning,      // tasks are running; nothing for the person now
    Blocked           // unfinished tasks, none can start (see blocked)
};
std::string_view nextActionKindName(NextActionKind k);

struct TaskWait {
    std::string key;
    std::string role;
    TaskState state = TaskState::Queued;
    std::vector<std::pair<std::string, TaskState>> waitingFor;  // unfinished prerequisites and their states
    std::string reason;  // plain words, e.g. "waits for harmony@song (running)"
};

struct NextActionView {
    NextActionKind kind = NextActionKind::Done;
    bool personAction = false;  // the next step is the person's
    std::string task;           // plan key, when the action concerns one task
    std::string text;           // plain sentence
    std::vector<TaskWait> blocked;  // queued tasks whose prerequisites are not all done (topological order)
    std::size_t done = 0, unfinished = 0, total = 0;  // actual counts; no percentage, no estimate
    std::string countsText;  // "4 of 14 tasks done; 10 unfinished"
};

// Read-only. Errors: orch.session.not_found, orch.session.corrupt, orch.mode.record, ws.journal.*, ws.store.*.
Result<NextActionView> nextAction(ws::WorkspaceService& song, SessionService& sessions, ws::RequestJournal& journal, const ws::SessionId& session);

}  // namespace mg::orch
