# Tasks: MG-360 Task assignment

**Input**: Design documents in `specs/360-mg-360-task-assignment/`.
**Tests**: Requested. The acceptance criterion is: each task is attributable and reassignable without changing the approved score. Per the constitution (V), tests are written before the code.

## Phase 1: Setup

- [X] T001 Declare `TaskScope`, `TaskAssignment`, `AssignmentRecord`, `isValidProviderProfileId`, `validateAssignment`, JSON, and `AssignmentService` in include/midigenesis/orchestration/task_assignment.h, as described in contracts/task-assignment.md. Add `assignment` and `assignmentVersion` to `SessionTaskView` in session_service.h.

## Phase 2: Tests first (red)

- [X] T002 [P] Write tests/unit/test_task_assignment.cpp (QtTest, memory store) covering US1–US3 (T004, T006, T008).
- [X] T003 [P] Extend tests/workspace_qt/test_session_sqlite.cpp so it reassigns tasks before the store closes and checks that the assignment history is identical after reopen (SC-004).
- [X] T003a Build Release and record the expected failure in .autonomy/evidence/MG-360/red-phase-build.log.

## Phase 3: User Story 1 - Attribution (P1)

- [X] T004 [US1] Test that a new 16-task session has version 1 for every task, with default role, `offline`, region scope, branch head, no constraints, seed = session seed + queue, the actor of the creator, and the reason "initial plan". Test that `history()` returns one record per task.
- [X] T005 [US1] Implement JSON and validation in src/orchestration/task_assignment.cpp. Record version 1 in `SessionService::create`. Expose the current assignment in `loadSessionFrom`. Implement `current` and `history`.

## Phase 4: User Story 2 - Reassign without changing music (P1)

- [X] T006 [US2] Test reassignment:
  - Reassigning a queued task and a ready task (provider, scope, constraints, seed) creates version 2, leaves the state unchanged, and leaves the branch heads, the revision count, and both branches' snapshot envelope hashes unchanged.
  - Reassigning running, waiting_approval, succeeded or uncertain tasks fails with `orch.assign.state`.
  - Reassigning failed and interrupted tasks is accepted.
  - A no-op reassignment stores nothing.
  - Reassigning in a cancelled session fails with `orch.session.closed`.
- [X] T007 [US2] Implement `reassign`. It writes the task row mirror and the `task.assignment` event in one transaction.

## Phase 5: User Story 3 - Validation and stale refusal (P2)

- [X] T008 [US3] Test each refusal:
  - an unknown role fails with `orch.assign.role`
  - a malformed or key-shaped profile id (`sk-ant-fake...`, `pp_XYZ`, `pp_` with 15 hex digits) fails with `orch.assign.profile`
  - the reviewer role with a profile fails with `orch.assign.role_offline_only`
  - scope bars 0 or > 100000, more than 64 tracks, an empty or duplicate track, or a track containing a control character fails with `orch.assign.scope`
  - a duplicate or invalid constraint, or more than 32 constraints, fails with `orch.assign.constraints`
  - a base revision that is unknown or comes from another branch fails with `orch.assign.base`
  - a stale version fails with `orch.assign.stale`
  - an agent actor fails with `orch.assign.actor`
  - the system widening a scope beyond the planned task region fails with `orch.assign.scope` (analyze A1), while the user may widen it

  In every case nothing is stored.
- [X] T009 [US3] Implement the remaining validation, including the first-parent base walk of at most 1000 steps.

## Phase 6: Polish

- [X] T010 Extend tests/core_standalone/orchestration_tasks_check.cpp with a reassignment smoke check.
- [X] T011 Build Release (-j 16), then run the targeted ctest and the Qt-free core build and ctest. Save the logs to .autonomy/evidence/MG-360/.
- [X] T012 Write .autonomy/evidence/MG-360/README.md.

## Dependencies

- T001 comes before T002 and T003, which come before T003a.
- US1 comes before US2 and US3.

## Parallel Example

T002 and T003 can be written at the same time.

## Strategy

The MVP is US1 + US2. US3 hardens the validation.

## Phase 7: Convergence

- [X] T013 Document the `orch.assign.json` refusal (malformed stored or supplied assignment JSON) in contracts/task-assignment.md per plan: error codes (unrequested)
