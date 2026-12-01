# Tasks: MG-357 Task lifecycle

**Input**: Design documents from `specs/357-mg-357-task-lifecycle/`, which are [plan.md](plan.md), [spec.md](spec.md), [data-model.md](data-model.md) and [contracts/task-lifecycle.md](contracts/task-lifecycle.md).
**Tests**: Requested. The acceptance criterion is "Allowed transition table and invalid transition tests", and the work is test-first under constitution V.

## Phase 1: Setup

- [X] T001 Register the Qt-free check `core.orchestration_tasks` (target `orchestration_tasks_check`, linked to mg_core only) in tests/CMakeLists.txt next to `core.provider_routing`.

## Phase 2: Foundational (tests first, red phase)

- [X] T002 Write the contract header declarations, as in plan.md, in include/midigenesis/orchestration/task_lifecycle.h. Do not add an implementation yet.
- [X] T003 [P] Write tests/unit/test_task_lifecycle.cpp, a QtTest suite that covers all user stories (T005, T008, T010 and T012 below).
- [X] T004 [P] Write tests/core_standalone/orchestration_tasks_check.cpp. It covers the matrix count, one user-only refusal, the restart rule and the projection, and prints `orchestration_tasks_check: OK`.
- [X] T004a Build Release and record the expected link or compile failure in .autonomy/evidence/MG-357/red-phase-build.log.

## Phase 3: User Story 1 - Honest task progress (P1)

**Goal**: the nine states and the allowed table. **Independent test**: the 81-pair matrix.

- [X] T005 [US1] Test: for every (from, to) pair in tests/unit/test_task_lifecycle.cpp, exactly the 23 table pairs are accepted for some actor. Self-moves and moves out of succeeded or cancelled fail with `orch.task.transition`. Names round-trip, and unknown names give nullopt.
- [X] T006 [US1] Implement the state names, `allTaskStates`, `isFinalTaskState`, the 23-row `taskTransitionTable`, `findTaskTransition` and `checkTaskTransition` in src/orchestration/task_lifecycle.cpp.
- [X] T007 [US1] Implement `taskTransitionTableToJson` (schema `mg.task.lifecycle/1`, actors in the order user, system, agent) and test that its output is deterministic.

## Phase 4: User Story 2 - Human control (P1)

**Goal**: actor permissions. **Independent test**: the system and agent actors are refused each user-only move.

- [X] T008 [US2] Test each of the 7 user-only moves (approve, reject, revise, retry, resume, retry_uncertain, resolve_failed) with system and agent actors (`orch.task.actor`) and with the user (accepted). Test that cancel is refused for agents. Test that the actor label `agent:unknown_role` and malformed labels fail with `orch.task.actor_label`.
- [X] T009 [US2] Implement `TaskActor`, `label()`, `parseTaskActor` (the agent role must be in `builtinRoleProfiles()`) and the actor checks in src/orchestration/task_lifecycle.cpp.

## Phase 5: User Story 3 - Restart rule (P2)

- [X] T010 [US3] Test `restartTarget` over 9 states × {sent, not sent}. Only running changes: interrupted when not sent, uncertain when sent. The resulting move is permitted for the system actor.
- [X] T011 [US3] Implement `restartTarget`.

## Phase 6: User Story 4 - Transition history (P2)

- [X] T012 [US4] Test `makeTaskTransition`: a reason of at most 2000 bytes is accepted, control characters other than tab fail with `orch.task.reason`, and sequence 0 fails with `orch.task.sequence`. Test that `replayTaskHistory` accepts queued→ready→running→waiting_approval→succeeded (sequences 1..4) and fails with `orch.task.history` on a gap, a mismatched `from`, a record for another task, an illegal pair or a non-permitted actor.
- [X] T013 [US4] Implement `checkTransitionReason`, `makeTaskTransition`, `replayTaskHistory` and `taskTransitionToJson`.

## Phase 7: Workspace status projection (FR-008)

- [X] T014 Test `workspaceStatusOf` for all 9 states and `taskStateFromWorkspaceStatus` for all 10 MG-319 statuses, including `rejected`→failed ("rejected") and `skipped`→cancelled ("skipped"). Unknown values give nullopt.
- [X] T015 Implement the projection and the reverse mapping.

## Phase 8: Polish

- [X] T016 Build Release (-j 16), run `ctest -R "test_task_lifecycle|core.orchestration_tasks"`, build the Qt-free core preset and run the core check. Save the logs in .autonomy/evidence/MG-357/.
- [X] T017 Write .autonomy/evidence/MG-357/README.md, listing what ran, the pass counts and the limits (no persistence: MG-359).

## Dependencies

T001–T004a come before every story. US1 comes before US2 (shared table). US3 and US4 only need US1. The projection phase is independent after T002.

## Parallel Example

T003 and T004 touch different files and can be written in parallel.

## Implementation Strategy

The MVP is US1 + US2: the table and the actor rules. US3, US4 and the projection are pure additions.

## Phase 9: Convergence

- [X] T018 Document the `orch.task.task` refusal (null task id) in contracts/task-lifecycle.md error codes per plan: error codes (unrequested)
