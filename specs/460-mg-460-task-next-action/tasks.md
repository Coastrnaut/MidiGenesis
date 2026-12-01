# Tasks: MG-460 Task next action

**Input**: specs/460-mg-460-task-next-action/ (plan, spec, research, data-model, contracts/next-action.md, quickstart).
Tests are required (constitution V).

## Phase 1: Setup

- [X] T001 Register `core.next_action` (executable `next_action_check`, mg_core only, "next_action_check: OK") in tests/composer_controls.cmake

## Phase 2: Foundational (tests first)

- [X] T002 Write `include/midigenesis/orchestration/next_action.h` per contracts/next-action.md
- [X] T003 [P] Write `tests/core_standalone/next_action_check.cpp` (guided steps with the MG-358 readiness oracle; unknown request; reopen; collaborative milestones; honesty regex; reads write nothing)
- [X] T004 [P] Write `tests/gui/test_next_action_card.cpp` (offscreen, SQLite, reopen in a new store instance)
- [X] T005 Build Release and record the red phase in .autonomy/evidence/MG-460/red-phase.log

## Phase 3: User Story 1 - What happens next (P1)

- [X] T006 [US1] Implement `nextAction` precedence (closed; pending decisions; resume; done; plan; milestones; start; review; uncertain; failed; milestone review; first ready task in an open milestone; ready; running; interrupted; blocked) in src/orchestration/next_action.cpp

## Phase 4: User Story 2 - Why tasks wait (P1)

- [X] T007 [US2] Implement waiting reasons from `readyTasks(graph, states).blocked` ("waits for k (state), ...")

## Phase 5: User Story 3 - Honest counts (P2)

- [X] T008 [US3] Counts text "N of M tasks done; K unfinished"; no percentage/estimate
- [X] T009 [US3] Implement src/gui/next_action_card.{h,cpp} ("Your step:"/"Next:" headline, counts label, waiting list, accessible names)

## Phase 6: Polish

- [X] T010 [P] Research note docs/round3/research/mg-460-task-next-action.md; register S822; capability rows; research and ux checks
- [X] T011 Release build, targeted ctest plus governance/docs/ux, core Release build and test; logs in .autonomy/evidence/MG-460/
- [X] T012 Scoped commit `feat(mg-460): ...`

## Dependencies

T001-T005 first; US1, US2 same file (sequential); US3 after; polish last.

## Phase 7: Convergence

- [X] T013 Add a core.next_action scenario where every Foundation task is finished in a collaborative session: next action approve_milestone per Spec Edge Cases (partial)
- [X] T014 Add a core.next_action scenario with ready tasks while the run is paused: next action is the person's resume step, text says nothing runs (a paused run offers Resume before any blocked state) per Spec Edge Cases (partial)
- [X] T015 Add a core.next_action scenario with an uncertain task after resume: next action decide_uncertain per FR-003 (partial)
