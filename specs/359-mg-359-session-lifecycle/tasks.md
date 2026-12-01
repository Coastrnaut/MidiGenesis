# Tasks: MG-359 Session lifecycle

**Input**: design documents in `specs/359-mg-359-session-lifecycle/`.
**Tests**: requested. The acceptance criterion is that a restart reconstructs the session without provider calls, and the constitution (V) requires test-first work.

## Phase 1: Setup

- [X] T001 Register `tests/workspace_qt/test_session_sqlite.cpp` in tests/CMakeLists.txt next to `test_workspace_sqlite`, linking `mg_workspace_qt`.

## Phase 2: Foundational (store port + red phase)

- [X] T002 Declare the store records and port methods in include/midigenesis/workspace/store.h:
  - `SessionMode`, `SessionStatus` and their names
  - `SessionRecord` (`policy` ≤ 16384 bytes)
  - `TaskRecord` (`role` 1..32, `scope` ≤ 4000 bytes, `readSet`/`writeSet` ≤ 16384, `providerProfile` 1..64, `callBudget` ≥ 0, `reason` ≤ 2000)
  - `TaskDependencyRecord`
  - Reader methods: `sessions`, `session`, `tasks`, `taskDependencies`, `eventsFor`
  - Write methods: `insertSession`, `updateSession`, `insertTask`, `updateTask`, `insertTaskDependency`
- [X] T003 Declare `orch::SessionService`, `SessionConfig`, `SessionStage`, `SessionView`, `SessionTaskView` and `RecoveryReport` in include/midigenesis/orchestration/session_service.h, per contracts/session-service.md.
- [X] T004 [P] Write tests/unit/test_session_service.cpp (QtTest, `MemoryWorkspaceStore`) covering US1–US3 (T007, T010, T013).
- [X] T005 [P] Write tests/workspace_qt/test_session_sqlite.cpp. The test runs on a temporary workspace file: create a session, make moves, close, reopen, load, compare, crash-recover, and assert 0 calls to a counting `ScriptedModelProvider`.
- [X] T005a Build Release and record the expected compile/link failure in .autonomy/evidence/MG-359/red-phase-build.log.
- [X] T006 Implement the memory store methods in src/workspace/store.cpp:
  - Copy-on-write state, as for the existing records.
  - Enforce foreign keys: the session's branch exists, the task's session and base revision exist, and dependencies refer to tasks in the same session.
  - Enforce bounds and the vocabularies.
  - Report errors as `ws.store.constraint`.

## Phase 3: User Story 1 - Restart reconstructs the session (P1)

- [X] T007 [US1] Test that a session created from `planSongDag` (16 tasks) and then reloaded is equal on every field: mode, branch, stage, policy values, brief, queue order, keys, kinds, regions, roles, prerequisites and states. Repeat after several moves. Test that `list()` returns the session.
- [X] T008 [US1] Implement `SessionService::create` (one transaction) in src/orchestration/session_service.cpp. It writes the brief blob, the session row and policy JSON, and the task rows in topological order with their scope JSON and queue position. It also writes the dependencies and the `session.created` event. Then implement `load` (rebuild the `TaskGraph`, replay the history, check the projection) and `list`.
- [X] T009 [US1] Implement the SQLite adapter methods in src/workspace_qt/sqlite_store.cpp, using constant SQL and bound values only. Run scripts/workspace_access_check.py.

## Phase 4: User Story 2 - Crash recovery (P1)

- [X] T010 [US2] Test `recoverAfterRestart`:
  - A running task with dispatch intent becomes uncertain, and one without intent becomes interrupted. Each move is recorded as a system transition with a restart reason.
  - The session becomes interrupted.
  - A second recovery changes nothing.
  - `resume` by the system is refused, and `resume` by the user is accepted.
  - Recovery never changes task states other than running.
  - `markDispatchIntent` on a task that is not running is refused with `orch.session.dispatch`.
- [X] T011 [US2] Implement `markDispatchIntent` and `recoverAfterRestart`, which must be idempotent and must not dispatch.

## Phase 5: User Story 3 - Atomic, stale-safe changes (P2)

- [X] T012 [US3] Test:
  - transitions with the correct expected state and count succeed;
  - a stale state or count gives `orch.session.stale`;
  - an illegal move or actor is refused by MG-357;
  - a `failNextCommitForTest` failure leaves the state unchanged;
  - stage advance by the system goes one step only, while the user may set any stage;
  - only the user may change mode;
  - pause and resume are user-only;
  - cancel cancels every non-final task;
  - complete requires every task to be final;
  - moves on a closed session give `orch.session.closed`;
  - a main-branch target outside guided mode gives `orch.session.branch`;
  - a corrupted stored status gives `orch.session.corrupt` on load.
- [X] T013 [US3] Implement `transition`, `setStage`, `setMode`, `pause`, `resume`, `cancel` and `complete`.

## Phase 6: Polish

- [X] T014 Extend tests/core_standalone/orchestration_tasks_check.cpp with a memory-store create → transition → recover → load round trip.
- [X] T015 Build Release (-j 16) and run ctest `-R "test_session_service|test_session_sqlite|core.orchestration_tasks|test_workspace_sqlite|test_workspace_writer|test_provider_budget_sqlite|test_provider_audit_sqlite|test_workspace"`, the workspace access check, and the core-only build and ctest. Save the logs to .autonomy/evidence/MG-359/.
- [X] T016 Write .autonomy/evidence/MG-359/README.md.

## Dependencies

T002 and T003 come before T004 and T005, which come before T005a, which comes before T006. US1 comes before US2 and US3, which share the service. T009 (SQLite) is needed only for T005.

## Parallel example

T004 and T005 can run in parallel, and so can T006 (memory) and T009 (SQLite).

## Strategy

The MVP is US1: durable create/load on both stores. US2 adds recovery, and US3 hardens every mutation.

## Phase 7: Convergence

- [X] T017 Report recovery without storing on a read-only workspace (`RecoveryReport::stored = false`) per spec: Edge Cases (partial)
- [X] T018 Allow system cancel moves of single tasks while the session is paused or interrupted per data-model: rules (partial)
