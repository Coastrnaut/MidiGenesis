# Tasks: See a crescendo before it is applied

**Input**: design documents in this folder. **Tests**: written and compiled, not run in this build phase.

## Phase 1: Setup

None.

## Phase 2: Foundational

None.

## Phase 3: User Story 1 - Know the numbers first

**Independent test**: the first task of this phase.

- [x] T001 [US1] Write `tests/gui/test_layered_roll_tools.cpp`, `crescendoPreview` (FR-001 to FR-004)
- [x] T002 [US1] Add the list of changes to `src/pianoroll/velocity.cpp` (FR-001, FR-002)
- [x] T003 [US1] Show numbers and hold a ramp in `src/gui/velocity_lane.cpp` (FR-001, FR-003, FR-004)

## Phase 4: Polish

- [x] T004 Describe it in `docs/lab/reference/production/piano-roll-tools.md` and `src/gui/shortcut_help.cpp`
- [x] T005 Add rows to `tests/test-audit.tsv` and `docs/lab/engineering/gates/core-step-dropped-tests.tsv`
- [x] T006 Compile the window, the core tests and the window tests without warnings
- [x] T007 Run the new tests (left to the final test run) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

The stories follow in order. Within a story the test is written before the code.

## Parallel example

The document can be written beside the code.

## Phase 5: Second pass of checklist, analysis and convergence (2026-12-13)

- [x] T008 [US1] Say that nothing is selected in `src/gui/velocity_lane.cpp` (Edge Cases)
- [x] T009 [US1] Add the case to `crescendoPreview` in `tests/gui/test_layered_roll_tools.cpp`
- [x] T010 Compile the window and the window tests
