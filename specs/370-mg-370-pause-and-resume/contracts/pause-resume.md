# Contract: pause and resume (`include/midigenesis/orchestration/pause_resume.h`)

```cpp
namespace mg::orch {
enum class PausePhase { Running, Pausing, Paused };   // running | pausing | paused
struct PauseState { PausePhase phase; std::size_t runningTasks; std::optional<ws::CheckpointId> checkpoint; };
struct PauseRequestResult { std::vector<ws::TaskId> requeued; std::vector<ws::AttemptId> abandoned; PauseState state; };
struct ResumePlan { std::optional<ws::CheckpointInfo> checkpoint; std::vector<std::string> completed, toRun, waitingApproval,
                    interrupted, uncertain, failed; std::vector<ws::PendingDecision> pendingDecisions; };
struct ResumeReport { std::vector<ws::TaskId> requeued; std::size_t kept; std::vector<std::string> untouched; };

class PauseControl {
public:
    PauseControl(ws::WorkspaceService& song, SessionService& sessions, ws::RequestJournal& journal,
                 ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});
    Result<PauseRequestResult> requestPause(const ws::SessionId&, const TaskActor&, std::string reason);
    Result<PauseState> settle(const ws::SessionId&);
    Result<PauseState> state(const ws::SessionId&);
    Status checkTransition(const ws::TaskId&, TaskState to);
    Status admit(const ws::SessionId&);
    Status admitTask(const ws::TaskId&);
    Result<ResumePlan> resumePlan(const ws::SessionId&);
    Result<ResumeReport> resume(const ws::SessionId&, const TaskActor&);
};
}
```

Errors: `orch.pause.not_permitted`, `orch.pause.pending`, `orch.pause.paused`, `orch.pause.unknown_request`,
`orch.pause.reason`, `orch.session.*`, `ws.journal.*`, `ws.service.*`, `ws.store.*`.
