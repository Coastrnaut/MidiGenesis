# Contract: next action (MG-460)

Header `include/midigenesis/orchestration/next_action.h`, namespace `mg::orch`. mg_core: no Qt, no network.

```cpp
enum class NextActionKind { Done, Closed, DecideRequest, Resume, ApprovePlan, DefineMilestones, StartRun, ReviewCandidate,
                            DecideUncertain, RetryFailed, ApproveMilestone, RunTask, WaitRunning, Blocked };
std::string_view nextActionKindName(NextActionKind);
struct TaskWait { std::string key, role; TaskState state; std::vector<std::pair<std::string, TaskState>> waitingFor; std::string reason; };
struct NextActionView { NextActionKind kind; bool personAction; std::string task, text; std::vector<TaskWait> blocked;
                        std::size_t done, unfinished, total; std::string countsText; };
// Read-only. Errors: orch.session.not_found, orch.session.corrupt, orch.mode.record, ws.journal.*, ws.store.*.
Result<NextActionView> nextAction(ws::WorkspaceService&, SessionService&, ws::RequestJournal&, const ws::SessionId&);
```

Precedence (FR-003): closed, pending request decision, resume, done, plan approval, milestones, start, waiting approval,
uncertain, failed, milestone review, first ready task (open milestone), ready task, running task, interrupted task,
blocked.
