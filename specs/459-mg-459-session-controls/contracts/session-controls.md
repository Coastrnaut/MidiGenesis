# Contract: session controls (MG-459)

Header `include/midigenesis/orchestration/session_controls.h`, namespace `mg::orch`. mg_core: no Qt, no network.

```cpp
enum class SessionControl { Start, Pause, Resume, Cancel, SaveClose };  // start | pause | resume | cancel | save_close
struct ControlAvailability { SessionControl control; bool available; std::string reason; };
struct SessionControlState { ws::SessionId session; ws::SessionMode mode; ws::SessionStatus status; PausePhase phase;
                             bool started; std::array<std::size_t, kTaskStateCount> counts; std::size_t pendingDecisions;
                             std::vector<ControlAvailability> controls; };
std::string taskCountsText(const SessionControlState&);   // "2 queued, 1 running (of 3 tasks)"; never a percentage
std::string sessionStatusText(const SessionControlState&);
struct CloseReport { std::optional<ws::CheckpointId> checkpoint; std::vector<std::string> running; std::size_t pendingDecisions;
                     std::array<std::size_t, kTaskStateCount> counts; };
struct ReopenReport { RecoveryReport recovery; SessionControlState state; };

class SessionControls {
public:
    SessionControls(ws::WorkspaceService&, SessionService&, ws::RequestJournal&, ws::IdGenerator& = ws::processIdGenerator(), Clock = {});
    Result<SessionControlState> state(const ws::SessionId&);
    Result<SessionControlState> start(const ws::SessionId&, const TaskActor&);
    Result<SessionControlState> pause(const ws::SessionId&, const TaskActor&, std::string reason = ...);
    Result<SessionControlState> resume(const ws::SessionId&, const TaskActor&);
    Result<SessionControlState> cancel(const ws::SessionId&, const TaskActor&, std::string reason = ...);
    Result<CloseReport> saveAndClose(const ws::SessionId&, const TaskActor&);
    Result<ReopenReport> reopen(const ws::SessionId&);   // restart rule only; never dispatches
    Status admitTask(const ws::TaskId&);                  // dispatcher gate
    CancellationSignal& signal();
};
```

Errors: `orch.controls.not_permitted`, `orch.controls.unavailable` (message carries the reason),
`ws.service.read_only`, the errors of MG-369/370/371 and `orch.controls.not_started` (gate).
