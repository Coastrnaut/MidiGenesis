# Implementation Plan: MG-359 Session lifecycle

**Branch**: worktree branch (spec dir `359-mg-359-session-lifecycle`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

The feature adds durable orchestration sessions on top of the MG-319 tables, without a new migration.

1. **Store port** (`include/midigenesis/workspace/store.h`). New records: `SessionRecord` (the `sessions` table), `TaskRecord` (`tasks`) and `TaskDependencyRecord` (`task_dependencies`).
   - Reader methods: `sessions()`, `session(id)`, `tasks(session)`, `taskDependencies(session)` and `eventsFor(subject)` (oldest first).
   - Write methods: `insertSession`, `updateSession`, `insertTask`, `updateTask` and `insertTaskDependency`.
   - Implementations: `MemoryWorkspaceStore` (`src/workspace/store.cpp`) and `SqliteWorkspaceStore` (`src/workspace_qt/sqlite_store.cpp`). The SQLite adapter uses constant SQL with bound parameters (the `workspace_access_check` rule).
2. **Core service** `orch::SessionService` (`include/midigenesis/orchestration/session_service.h`, `src/orchestration/session_service.cpp`), Qt-free:
   - `create`, `load`, `list`
   - `transition`, with the expected from-state and transition count
   - `markDispatchIntent`
   - `setStage`, `setMode`
   - `pause`, `resume`, `cancel`, `complete`
   - `recoverAfterRestart`

   Every mutation is one store transaction. The service takes no provider, network or clock; time comes from an injected clock.

### Persistence mapping

| Data | Record and field |
|---|---|
| Session config, stage, seed | `sessions.policy` JSON `{"schema":"mg.session/1","stage","checkpointSeconds","maxRevisionRounds","seed"}` (≤ 16 KiB) |
| Mode, branch target, status | `sessions.mode`, `branch_id`, `status` |
| Brief | `blobs` kind `brief`; `sessions.brief_hash` |
| Planned task | `tasks` row: `scope` JSON `{"schema":"mg.task.plan/1","key","kind","region","queue"}` (≤ 4000 bytes); `role`; `base_revision` = branch head at creation; `provider_profile` `offline`; `seed` = session seed + queue position; `call_budget` 0; `status` = MG-357 projection; `reason` = last transition reason |
| Dependencies | `task_dependencies(task_id, depends_on)` |
| Exact state and history | `events` kind `task.transition`, subject = task id, payload = `taskTransitionToJson` |
| Dispatch intent | `events` kind `task.dispatch_intent`, payload `{"afterSequence":n}` (active iff the task is running and n equals its transition count) |
| Session changes | `events` kinds `session.created`, `session.stage`, `session.mode`, `session.status`, subject = session id |

Loading replays each task's `task.transition` events (MG-357 `replayTaskHistory`). The replayed state must project to the stored `tasks.status`; otherwise the load fails with `orch.session.corrupt`.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; `static_assert` for constants.
**Primary Dependencies**: mg_core (workspace store port, ids, UTC time, blob store; orchestration lifecycle and DAG); Qt Sql only in `mg_workspace_qt`.
**Storage**: the existing MG-319 tables; no migration.
**Testing**:
- `tests/unit/test_session_service.cpp` (QtTest, memory store): create/load equality, transitions, stale refusal, failed commit, stage/mode/status rules, crash recovery and idempotence, closed-session refusal, corrupt history.
- `tests/workspace_qt/test_session_sqlite.cpp`: the same scenario on a SQLite file across close and reopen, with a counting mock provider that must stay at 0 calls.
- `tests/core_standalone/orchestration_tasks_check.cpp`: extended with a memory-store create, recover and load round trip.

**Constraints**: offline, no provider, single writer (store write transactions), bounded JSON sizes.

## Constitution Check

| Principle | How the plan meets it | Result |
|---|---|---|
| II (offline core) | No network or provider in the service | Pass |
| Studio 2.0 durability | Atomic transactions, stale refusal, no automatic network on reopen, honest restart states | Pass |
| VII (no credentials or personal paths) | Records hold ids, labels and bounded JSON only | Pass |
| V (test first) | Red-phase log before implementation | Planned |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/workspace/store.h                (records + port methods)
src/workspace/store.cpp                              (memory store)
src/workspace_qt/sqlite_store.cpp                    (SQLite store)
include/midigenesis/orchestration/session_service.h
src/orchestration/session_service.cpp
tests/unit/test_session_service.cpp
tests/workspace_qt/test_session_sqlite.cpp           (+ tests/CMakeLists.txt registration)
tests/core_standalone/orchestration_tasks_check.cpp  (extended)
```

## Complexity Tracking

| Choice | Why | Simpler alternative rejected |
|---|---|---|
| Extending the store port (pure virtuals) instead of a separate store | Single writer and atomicity with revisions (approval) belong to one transaction | A separate store would be a second writer on the same database |
