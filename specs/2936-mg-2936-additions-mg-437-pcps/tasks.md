# Tasks: Duplicate a section beside a locked drum track, in a small window

**Input**: design documents in `specs/2936-mg-2936-additions-mg-437-pcps/`

**Tests**: written and compiled, not run; every run is deferred to the final test run.

## Phase 1: Setup

- [X] T001 Register `backlog.mg_2936.ac01_duplicate_with_locked_drums` and `backlog.mg_2936.ac01_section_panel_at_1280x720` in
  tests/qt/CMakeLists.txt, with their rows in tests/test-audit.tsv

## Phase 2: User Story 1 - A locked drum track stops the duplicate (P1)

**Goal**: proof for the duplicate. **Independent test**: the slot itself.

- [X] T002 [US1] Write the slot `duplicateWithLockedDrums` in tests/gui/test_section_edit_panel.cpp: refused with the lock, allowed with
  notes in place, preview without effect until Commit (FR-001, FR-002, SC-001)

## Phase 3: User Story 2 - Preview and Commit in a small window (P1)

**Goal**: both buttons within reach. **Independent test**: the slot itself.

- [X] T003 [US2] Write the slot `sectionPanelReachable` in tests/gui/test_responsive_layout.cpp: open, reach, preview, fold, open again,
  commit (FR-003, FR-004, SC-002, SC-003)

## Phase 4: Polish

- [X] T004 Correct the remark "Not docked yet" in src/gui/section_edit_panel.h (FR-005)
- [X] T005 Compile the touched targets, warnings as errors
- [X] T006 Run the new tests; if one fails, correct the program (FR-005; run deferred to the final test run) (met: backlog.mg_2936.ac01_duplicate_with_locked_drums and backlog.mg_2936.ac01_section_panel_at_1280x720 passed in the gate on 2545c2dbc6, judged by the independent reader 2026-12-23)

## Dependencies

None between the stories.

## Implementation Strategy

Two slots, one commit.
