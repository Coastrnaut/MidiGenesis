# Tasks: Exact values, a way back, and a snap switch

**Input**: design documents in this folder. **Tests**: written and compiled, not run in this build phase.

## Phase 1: Setup

None.

## Phase 2: Foundational

None.

## Phase 3: User Story 1 - Say the value

**Independent test**: the first task of this phase.

- [ ] T001 [US1] Write `tests/gui/test_layered_roll_tools.cpp`, `setVelocity` (FR-003)
- [ ] T002 [US1] Add the command to `src/gui/pianoroll_raster.cpp` and `src/gui/roll_resize_bar.cpp` (FR-003)

## Phase 4: User Story 2 - Go back

**Independent test**: the first task of this phase.

- [ ] T003 [US2] Extend `tests/core_standalone/pianoroll_tools_check.cpp`, modes `zoom_history` and `trackpad` (FR-004, FR-006)
- [ ] T004 [US2] Add the history to `src/pianoroll/navigation.cpp` and the key to `src/gui/pianoroll_raster.cpp` (FR-004)

## Phase 5: User Story 3 - Nothing happens unasked

**Independent test**: the first task of this phase.

- [ ] T005 [US3] Extend both tests, mode `reasons`, and `snapSwitch`, `pickerCancel`, `rangeAndJumpAreDistinct` (FR-001, FR-002, FR-005, FR-007)
- [ ] T006 [US3] Add the switch in `src/gui/roll_resize_bar.cpp` (FR-005)
- [ ] T007 [US3] Add the reasons to `src/pianoroll/snap.cpp` and show them in `src/gui/pianoroll_edit.cpp` (FR-007)

## Phase 6: Polish

- [ ] T008 Describe it in `docs/lab/reference/production/piano-roll-tools.md` and `src/gui/shortcut_help.cpp`
- [ ] T009 Add rows to `tests/test-audit.tsv` and `docs/lab/engineering/gates/core-step-dropped-tests.tsv`
- [ ] T010 Compile the window, the core tests and the window tests without warnings
- [ ] T011 Run the new tests (left to the final test run)

## Dependencies

The stories follow in order. Within a story the test is written before the code.

## Parallel example

The document can be written beside the code.
