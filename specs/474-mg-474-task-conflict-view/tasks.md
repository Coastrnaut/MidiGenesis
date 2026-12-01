# Tasks: MG-474 Task conflict view

**Input**: spec.md, plan.md, data-model.md, contracts/task-conflicts.md, research.md
**Tests**: required (test-first, red-phase log in .autonomy/evidence/MG-474/).

## Phase 1: Setup

- [X] T001 Register `core.task_conflicts` (task_conflicts_check, mg_core only) in tests/agent_insight.cmake
- [X] T002 [P] Register source S853 and write docs/round3/research/mg-474-task-conflict-view.md

## Phase 2: Foundational

- [X] T003 Declare the contract in include/midigenesis/orchestration/task_conflicts.h with failing stubs in src/orchestration/task_conflicts.cpp and a stub src/gui/task_conflict_panel.{h,cpp}
- [X] T004 Write tests/core_standalone/task_conflicts_check.cpp (oracle, actions, refusals, NFR-002 timing smoke) and tests/gui/test_task_conflict_panel.cpp; record the red phase in .autonomy/evidence/MG-474/

## Phase 3: User Story 1 - Overlapping scopes (P1)

- [X] T005 [US1] Implement scope overlaps (independent in the stored graph, shared bars, shared tracks with "empty = every track") in src/orchestration/task_conflicts.cpp (FR-001)

## Phase 4: User Story 2 - Conflicting proposals (P1)

- [X] T006 [US2] Implement pending candidates (minus decided and superseded), change items (footprint plus "note:<id>"), changeOverlap and proposal conflicts; recorded conflicts; damaged records as notes; text() (FR-002, FR-003, FR-008)

## Phase 5: User Story 3 - Compare, rebase or reject; no merge (P1)

- [X] T007 [US3] Implement TaskConflictActions compare / rebase / reject and conflictActions() = {compare, rebase, reject} (FR-004..FR-007)
- [X] T008 [US3] Implement src/gui/task_conflict_panel.{h,cpp}: overlaps and conflicts tables, the five action buttons with mnemonics, result text, full text, status (FR-009)

## Phase 6: Polish

- [X] T009 [P] Capability map rows in docs/round3/ux/capability-map.md
- [X] T010 Release build, targeted ctest (conflicts, panel, conflict resolution, approval inbox, guided mode, candidate store regressions), core-only Release build/ctest, research and ux checks; logs and README in .autonomy/evidence/MG-474/

## Dependencies

T001, T003 -> T004 -> US1 -> US2 -> US3 -> polish. T002 and T009 are independent.

## Optional real validation (not automated, not claimed)

Resolve conflicts between real Claude and Qwen proposals once the owner authorizes real provider runs (not done here).
