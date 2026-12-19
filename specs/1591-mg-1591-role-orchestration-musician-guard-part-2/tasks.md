# Tasks: Optional tasks with a planned fallback (MG-1591)

## Phase 1: Foundational

- [X] T001 Add `optional`, `fallback` to PlannedTask, `FallbackUse`, `BlockedTask::reason`, `ReadyReport::fallbacks` and `checkCanStart` declarations in include/midigenesis/orchestration/task_dag.h
- [X] T002 Validate fallback in `TaskGraph::addTask` ("1..200 bytes when optional, empty otherwise", `orch.dag.fallback`) and write/read `optional`/`fallback` only when set in src/orchestration/tasks/task_dag.cpp (FR-001, FR-005)

## Phase 2: User Story 1 - skip uses fallback (P1)

- [X] T003 [US1] `readyTasks`: a Cancelled optional prerequisite is satisfied and recorded as a FallbackUse in src/orchestration/tasks/task_dag.cpp (FR-002)

## Phase 3: User Story 2 - blocked moves name the prerequisite (P1)

- [X] T004 [US2] Blocked reason text and `checkCanStart` (`orch.dag.unknown`, `orch.dag.blocked`) in src/orchestration/tasks/task_dag.cpp (FR-003, FR-004)

## Phase 4: Tests and polish

- [X] T005 Check program tests/core_standalone/optional_task_fallback_check.cpp, registered in tests/core/CMakeLists.txt as `backlog.cap_0215.ac02_optional_task_fallback` (SC-001..003)
- [X] T006 Build; run the check plus `core.orchestration_tasks` and the agentviz task checks (owner rule 2026-12-19: only the feature's own test ran, backlog.cap_0215.ac02_optional_task_fallback, passed; the wider area tests are left to the gate)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006.
