# Tasks: MG-2966 piano roll additions

**Input**: [spec.md](spec.md), [plan.md](plan.md)

## Phase 1: Setup

- [ ] T001 Write the window rig and fixture song in tests/gui/test_roll_additions.cpp and register `gui.roll_additions` in tests/qt/CMakeLists.txt

## Phase 2: User Story 1 - select and edit (P1)

- [ ] T002 [US1] Slot `lasso` in tests/gui/test_roll_additions.cpp (FR-002, FR-010)
- [ ] T003 [US1] Slot `keyboardCursor` in tests/gui/test_roll_additions.cpp (FR-003, FR-010)
- [ ] T004 [US1] Slot `overlapPicker` in tests/gui/test_roll_additions.cpp (FR-004, FR-010)
- [ ] T005 [US1] Slot `gestureUndo` in tests/gui/test_roll_additions.cpp (FR-005)

## Phase 3: User Story 2 - read the roll (P1)

- [ ] T006 [US2] Slot `cues` in tests/gui/test_roll_additions.cpp (FR-001)
- [ ] T007 [US2] Slot `zoomAndFit` in tests/gui/test_roll_additions.cpp (FR-006, FR-010)
- [ ] T008 [US2] Slot `guides` in tests/gui/test_roll_additions.cpp (FR-007, FR-010)
- [ ] T009 [US2] Slot `drumLanes` in tests/gui/test_roll_additions.cpp (FR-008, FR-010)
- [ ] T010 [US2] Slot `keyboardStrip` in tests/gui/test_roll_additions.cpp (FR-009, FR-010)

## Phase 4: Close

- [ ] T011 Repair in src/gui any behaviour a slot finds missing in the window (SC-003)
- [ ] T012 Planted failures: switch all nine behaviours off in a throwaway build, see all nine slots fail, revert (SC-002)
- [ ] T013 Run `gui.roll_additions` and the existing `test_layered_roll_*` tests green (SC-001)

**Order**: T001 first; T002 to T010 in any order (one file); then T011 to T013.
**First useful part**: User Story 1.
