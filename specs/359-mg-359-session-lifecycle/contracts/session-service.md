# Contract: orchestration session service (MG-359)

The service is declared in `midigenesis/orchestration/session_service.h` and is part of mg_core. It does not use Qt, and it has no provider or network access.

```cpp
class SessionService {
public:
  using Clock = std::function<ws::UtcTime()>;
  SessionService(ws::WorkspaceStore& store, ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});
  Result<SessionView> create(const DurableSessionConfig& config, const TaskGraph& plan, const TaskActor& actor);
  Result<SessionView> load(const ws::SessionId& id);
  Result<std::vector<ws::SessionRecord>> list();
  Result<TaskTransition> transition(const ws::TaskId& task, TaskState expectedFrom, std::uint32_t expectedCount, TaskState to,
                                    const TaskActor& actor, std::string reason);
  Status markDispatchIntent(const ws::TaskId& task, std::uint32_t expectedCount);
  Status setStage(const ws::SessionId&, DurableSessionStage, const TaskActor&);
  Status setMode(const ws::SessionId&, ws::SessionMode, const TaskActor&);
  Status pause(const ws::SessionId&, const TaskActor&);
  Status resume(const ws::SessionId&, const TaskActor&);
  Status cancel(const ws::SessionId&, const TaskActor&, std::string reason);
  Status complete(const ws::SessionId&, const TaskActor&);
  Result<RecoveryReport> recoverAfterRestart(const ws::SessionId&);
};
```

## Errors

### Session errors (`orch.session.*`)

| Code | Meaning |
|---|---|
| `not_found` | Unknown session or task. |
| `config` | Invalid mode, branch, brief, policy or stage. |
| `branch` | Unknown branch, or a main-branch target outside guided mode. |
| `stale` | The expected state or count differs from the stored one. |
| `closed` | The session is completed or cancelled. |
| `paused` | A non-user move was attempted while the session is paused or interrupted. |
| `actor` | A session action was attempted by an actor that may not perform it. |
| `stage` | The system skipped a stage or moved backwards. |
| `status` | The status change is not valid from the current status (for example, pausing a session that is not active). |
| `incomplete` | Complete was requested while some tasks are not final. |
| `corrupt` | The history does not replay, or the projection mismatches the stored status. |
| `dispatch` | A dispatch intent was recorded for a task that is not running. |

### Errors passed through

- `orch.task.*` errors from MG-357.
- `ws.store.*` errors from the store. After a failed commit, nothing is visible.

## Events

Each event payload is JSON of at most 16 KiB.

| Event | Subject | Payload |
|---|---|---|
| `task.transition` | task id | `taskTransitionToJson` |
| `task.dispatch_intent` | task id | `{"afterSequence":n}` |
| `session.created` | session id | `{"mode","branch","tasks":N}` |
| `session.stage` | session id | `{"from","to","actor"}` |
| `session.mode` | session id | `{"from","to","actor"}` |
| `session.status` | session id | `{"from","to","actor","reason"}` |
