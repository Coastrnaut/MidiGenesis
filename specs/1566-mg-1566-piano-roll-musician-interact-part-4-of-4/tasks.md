# Tasks: Exact values, a way back, and a snap switch

**Input**: design documents in this folder. **Tests**: written and compiled, not run in this build phase.

## Phase 1: Setup

None.

## Phase 2: Foundational

None.

## Phase 3: User Story 1 - Say the value

**Independent test**: the first task of this phase.

- [x] T001 [US1] Write `tests/gui/test_layered_roll_tools.cpp`, `setVelocity` (FR-003)
- [x] T002 [US1] Add the command to `src/gui/pianoroll_raster.cpp` and `src/gui/roll_resize_bar.cpp` (FR-003)

## Phase 4: User Story 2 - Go back

**Independent test**: the first task of this phase.

- [x] T003 [US2] Extend `tests/core_standalone/pianoroll_tools_check.cpp`, modes `zoom_history` and `trackpad` (FR-004, FR-006)
- [x] T004 [US2] Add the history to `src/pianoroll/navigation.cpp` and the key to `src/gui/pianoroll_raster.cpp` (FR-004)

## Phase 5: User Story 3 - Nothing happens unasked

**Independent test**: the first task of this phase.

- [x] T005 [US3] Extend both tests, mode `reasons`, and `snapSwitch`, `pickerCancel`, `rangeAndJumpAreDistinct` (FR-001, FR-002, FR-005, FR-007)
- [x] T006 [US3] Add the switch in `src/gui/roll_resize_bar.cpp` (FR-005)
- [x] T007 [US3] Add the reasons to `src/pianoroll/snap.cpp` and show them in `src/gui/pianoroll_edit.cpp` (FR-007)

## Phase 6: Polish

- [x] T008 Describe it in `docs/lab/reference/production/piano-roll-tools.md` and `src/gui/shortcut_help.cpp`
- [x] T009 Add rows to `tests/test-audit.tsv` and `docs/lab/engineering/gates/core-step-dropped-tests.tsv`
- [x] T010 Compile the window, the core tests and the window tests without warnings
- [x] T011 Run the new tests (left to the final test run) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

The stories follow in order. Within a story the test is written before the code.

## Parallel example

The document can be written beside the code.

## Phase 7: Second pass of checklist, analysis and convergence (2026-12-13)

- [x] T012 [US3] Add the quantise command with the switch off to `snapSwitch` in `tests/gui/test_layered_roll_tools.cpp` (FR-005, FR-007)
- [x] T013 Compile the window tests
- [x] T014 [US2] Keep row height and place when other rows are shown, in `src/pianoroll/navigation.cpp`, with a case in mode `zoom_history` (FR-004)
- [x] T015 Compile the core library and the core tests
