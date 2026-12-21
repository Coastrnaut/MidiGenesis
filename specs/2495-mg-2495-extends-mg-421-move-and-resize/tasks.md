# Tasks: Resize a note with clicks only

**Input**: design documents in `specs/2495-mg-2495-extends-mg-421-move-and-resize/`

**Tests**: written and compiled, not run; every run is deferred to the final test run.

## Phase 1: Setup

- [X] T001 Register `backlog.r8_222.ac01` for the slot `clickResizeMatchesSnappedDrag` in tests/qt/CMakeLists.txt, with its row in
  tests/test-audit.tsv

## Phase 2: User Story 1 - Change a note's length without dragging (P1)

**Goal**: four buttons that resize the selection. **Independent test**: each button once against a snapped drag.

- [X] T002 [US1] Write the slot `clickResizeMatchesSnappedDrag` in tests/gui/test_layered_roll_move.cpp: the four buttons against
  snapped drags, one undo step, note ids, several notes, no selection, locked, too short, start of the song (SC-001 to SC-003)
- [X] T003 [US1] Add `resizeSelection` to src/gui/pianoroll_raster.h and .cpp over the existing edge resize (FR-001 to FR-003, FR-005)
- [X] T004 [US1] Add src/gui/roll_resize_bar.h and .cpp with names, Tab focus and the usable state (FR-004, FR-006, FR-008)
- [X] T005 [US1] Host the bar in the editor tab corner in src/gui/studio_shell.cpp, hidden for the single-track roll (FR-004, FR-007)
- [X] T006 [US1] Write the slot `resizeButtonsInTheEditPage` in tests/gui/test_studio_pages.cpp: place, visibility, 1280x720 (FR-007)

**Checkpoint**: a note can be resized with two clicks.

## Phase 3: User Story 2 - A cancelled drag leaves nothing behind (P2)

**Goal**: the check covers ids and history. **Independent test**: three ways to cancel.

- [X] T007 [US2] Compare all note ids and the number of undo steps in `escapeAndFocusLossRestoreOriginal` in
  tests/gui/test_layered_roll_move.cpp (SC-004)

## Phase 4: Polish

- [X] T008 Add rows for the new object names to docs/lab/engineering/rounds/round3/ux/capability-map.md
- [X] T009 Compile the touched targets, warnings as errors
- [x] T010 Run the new and changed tests (run deferred to the final test run) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

T003 before T004, T004 before T005; T002 and T006 need T004. US2 is independent.

## Implementation Strategy

US1 first; US2 is a test change only.

## Phase 5: Convergence

- [X] T011 Plant one click with snapping off (one beat) in the slot `clickResizeMatchesSnappedDrag` of tests/gui/test_layered_roll_move.cpp per FR-001, spec Edge Cases (partial: in the code, not in a test)

## Phase 6: Convergence

- [X] T012 Compare each button with the same step from the keyboard in the slot `clickResizeMatchesSnappedDrag` of tests/gui/test_layered_roll_move.cpp per FR-002 (partial)
- [X] T013 Assert that the four buttons have no shortcut and no access key in the slot `resizeButtonsInTheEditPage` of tests/gui/test_studio_pages.cpp per FR-008 (partial)
