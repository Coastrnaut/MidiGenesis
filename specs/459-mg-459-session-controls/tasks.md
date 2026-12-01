# Tasks: MG-459 Session controls

**Input**: specs/459-mg-459-session-controls/ (plan, spec, research, data-model, contracts/session-controls.md,
quickstart). Tests are required (constitution V).

## Phase 1: Setup

- [X] T001 Register `core.session_controls` (executable `session_controls_check`, mg_core only, "session_controls_check: OK") in tests/composer_controls.cmake

## Phase 2: Foundational (tests first)

- [X] T002 Write `include/midigenesis/orchestration/session_controls.h` per contracts/session-controls.md
- [X] T003 [P] Write `tests/core_standalone/session_controls_check.cpp` (guided lifecycle, save/close/reopen, crash reopen, collaborative and autonomous start)
- [X] T004 [P] Write `tests/gui/test_session_controls_bar.cpp` (offscreen, SQLite close and reopen, request census)
- [X] T005 Build Release and record the red phase in .autonomy/evidence/MG-459/red-phase.log

## Phase 3: User Story 1 - Start, pause, resume, cancel (P1)

- [X] T006 [US1] Implement `state` (counts per state, pending decisions, availability with reasons: "approve the plan first", "define the milestones first", read-only) in src/orchestration/session_controls.cpp
- [X] T007 [US1] Implement `start` (session.run_started; autonomous through MG-369 start with the MG-458 current policy limits), `pause` (MG-370 request + settle), `resume`, `cancel` (MG-371)
- [X] T008 [US1] Checks in session_controls_check.cpp: unavailable start refused, agent refused, pausing with a running task, resume, cancel keeps finished work and closes the gate

## Phase 4: User Story 2 - Save, close, reopen without background work (P1)

- [X] T009 [US2] Implement `saveAndClose` (pause, close checkpoint, session.closed_by_person) and `reopen` (recoverAfterRestart + session.reopened; never dispatches) and `admitTask`
- [X] T010 [US2] Checks: dispatch intent -> uncertain after reopen; request census unchanged (also after a second reopen); gate closed until Resume; crash reopen with and without running tasks; read-only refusals
- [X] T011 [US2] Implement src/gui/session_controls_bar.{h,cpp} (buttons with reasons in tooltip and property, counts and status labels, cancel confirmer defaulting to No, closeRequested signal, reopen())

## Phase 5: User Story 3 - Truthful status (P2)

- [X] T012 [US3] `taskCountsText` / `sessionStatusText` (counts only; pending decisions with the possible-charge note); GUI test asserts no percentage

## Phase 6: Polish

- [X] T013 [P] Research note docs/round3/research/mg-459-session-controls.md; register S821; capability-map rows; research_check and ux capability check
- [X] T014 Release build, targeted ctest plus governance/docs/ux, core-only build and test; logs in .autonomy/evidence/MG-459/
- [X] T015 Scoped commit `feat(mg-459): ...`

Optional real validation: none (no provider involved).

## Dependencies

T001-T005 first; US1 -> US2 (same source); US3 with US2; polish last.

## Phase 7: Convergence

- [X] T016 Assert a non-empty reason for every unavailable control in every state reached by core.session_controls per SC-003 (partial)
- [X] T017 Add a core.session_controls check of the autonomous start without a stored policy (version 0 limits: no provider request; start recorded) per Spec Edge Cases (partial)
