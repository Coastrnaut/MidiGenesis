# Tasks: MG-478 Task queue controls

**Input**: spec.md, plan.md, data-model.md, contracts/queue-controls.md, research.md
**Tests**: required (test-first, red-phase log).

## Phase 1: Setup

- [X] T001 Register `core.queue_controls` (pass regex "queue_controls_check: OK") in tests/agent_controls.cmake
- [X] T002 [P] Register sources S862, S863 (reuse S791) in docs/research/sources.json and docs/research/source-register.md; write docs/round3/research/mg-478-task-queue-controls.md

## Phase 2: Foundational

- [X] T003 Declare the contract in include/midigenesis/orchestration/queue_controls.h (QueueEntry, QueueView, QueueMove, readQueue, unfinishedDependents, queueVersion, QueueControls) with failing stubs in src/orchestration/queue_controls.cpp
- [X] T004 Write tests/core_standalone/queue_controls_check.cpp (mode fixture; skip oracle from TaskGraph::dependsOn written in the test; move, retry, skip, refusal and durability matrix; read-only store; 512-task timing) and tests/gui/test_queue_controls_panel.cpp; record the red phase in .autonomy/evidence/MG-478/

## Phase 3: User Story 1 - Reorder (P1)

- [X] T005 [US1] Implement readQueue, unfinishedDependents and queueVersion ("sha256 over id TAB queue TAB state TAB transitions") with per-control availability and reasons in src/orchestration/queue_controls.cpp (FR-001)
- [X] T006 [US1] Implement QueueControls::move: re-read inside one write transaction, pending-only, nearest pending neighbour, refuse passing a dependency (orch.queue.dependency) or an edge (orch.queue.edge), rewrite both task plan records' "queue" and append `task.queue_move` (FR-002, FR-003)

## Phase 4: User Story 2 - Skip (P1)

- [X] T007 [US2] Implement QueueControls::skip: eligible states queued, ready, failed, interrupted; refuse with every unfinished dependent named (orch.queue.hard_prerequisite); person cancel transition with reason "skipped by the person[: text]" ("<= 2000 bytes", orch.task.reason otherwise) (FR-004)

## Phase 5: User Story 3 - Retry (P1)

- [X] T008 [US3] Implement QueueControls::retry: failed -> queued, interrupted -> queued, uncertain -> queued only with acknowledgement (orch.queue.ack), else orch.queue.not_retryable (FR-005)

## Phase 6: User Story 4 - Panel, refusals (P2)

- [X] T009 [US4] Shared checks for every control: person only, read-only, closed session, stale version, unknown key (FR-006, FR-007)
- [X] T010 [US4] Implement src/gui/queue_controls_panel.{h,cpp}: queue rows in words, Alt+E/L/R/K/U shortcuts, acknowledgement check box, reason field, skip preview with dependents, status (FR-008)

## Phase 7: Polish

- [X] T011 [P] Capability map rows in docs/round3/ux/capability-map.md
- [X] T012 Release build, targeted ctest (core.queue_controls, test_queue_controls_panel, regressions core.agent_filters, session tests), core-only Release build and ctest, research and ux checks; logs and README in .autonomy/evidence/MG-478/ (divergence note: MG-459/MG-460 not merged, only MG-357..359 used)

## Dependencies

T001 -> T003 -> T004 -> US1 -> US2 -> US3 -> US4 -> polish.

## Test to requirement map

| Test | Requirements |
|---|---|
| core.queue_controls skip oracle | FR-004, SC-001 |
| core.queue_controls moves and reopen | FR-002, FR-003, SC-002 |
| core.queue_controls retry and refusals | FR-005, FR-006, SC-003 |
| core.queue_controls attempts/revisions unchanged | FR-007, SC-004 |
| test_queue_controls_panel | FR-001, FR-008 |

## Optional real validation (not automated, not claimed)

Owner walkthrough once the shell hosts the panel.

## Phase 8: Convergence

- [X] T013 Assert in tests/core_standalone/queue_controls_check.cpp that a damaged session (unreadable task plan record) makes readQueue and every control fail with orch.session.corrupt and stores nothing per spec Edge Cases (partial)
- [X] T014 Assert in tests/core_standalone/queue_controls_check.cpp that a skip reason over 2000 bytes is refused (orch.task.reason) with nothing stored per T007 (partial)
