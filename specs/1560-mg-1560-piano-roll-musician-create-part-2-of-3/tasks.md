# Tasks: Time range, swing inside it, and better new notes

**Input**: design documents in this folder. **Tests**: written and compiled, not run in this build phase.

## Phase 1: Setup

None.

## Phase 2: Foundational

None.

## Phase 3: User Story 1 - Select time, not only notes

**Independent test**: the first task of this phase.

- [x] T001 [US1] Write `tests/core_standalone/pianoroll_tools_check.cpp`, modes `time_range` and `swing`, and `tests/gui/test_layered_roll_tools.cpp`, `timeRangeKeys` and `swingInRange` (FR-001, FR-002, FR-003)
- [x] T002 [US1] Add the range to `src/pianoroll/gesture.cpp` and swing to `src/pianoroll/snap.cpp` (FR-001, FR-003)
- [x] T003 [US1] Add keys, band and menu in `src/gui/pianoroll_raster.cpp`, `src/gui/pianoroll_edit.cpp` and `src/gui/roll_resize_bar.cpp` (FR-002, FR-003)

## Phase 4: User Story 2 - Ramps that respect chords

**Independent test**: the first task of this phase.

- [x] T004 [US2] Extend `tests/core_standalone/pianoroll_tools_check.cpp`, mode `ramp` (FR-004)
- [x] T005 [US2] Add the ramp by note order to `src/pianoroll/velocity.cpp` and `src/gui/velocity_lane.cpp` (FR-004)

## Phase 5: User Story 3 - New and moved notes fit

**Independent test**: the first task of this phase.

- [x] T006 [US3] Extend both tests, mode `length` and `movedNoteSounds` (FR-005, FR-006)
- [x] T007 [US3] Keep the last length in `src/pianoroll/gesture.cpp` (FR-005)
- [x] T008 [US3] Play the dragged note in `src/gui/pianoroll_raster.cpp`, wired in `src/gui/studio_shell.cpp` (FR-006)

## Phase 6: Polish

- [x] T009 Describe it in `docs/lab/reference/production/piano-roll-tools.md` and `src/gui/shortcut_help.cpp`
- [x] T010 Add rows to `tests/test-audit.tsv` and `docs/lab/engineering/gates/core-step-dropped-tests.tsv`
- [x] T011 Compile the window, the core tests and the window tests without warnings
- [x] T012 Run the new tests (left to the final test run) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

The stories follow in order. Within a story the test is written before the code.

## Parallel example

The document can be written beside the code.

## Phase 7: Second pass of checklist, analysis and convergence (2026-12-13)

- [x] T013 [US1] Add the step without the grid and another song to `timeRangeKeys` in `tests/gui/test_layered_roll_tools.cpp` (FR-001)
- [x] T014 Compile the window tests
