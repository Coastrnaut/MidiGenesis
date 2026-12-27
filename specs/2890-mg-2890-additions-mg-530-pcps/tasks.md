# Tasks: An old screen-reader item never names another note

**Input**: design documents in `specs/2890-mg-2890-additions-mg-530-pcps/`

**Tests**: written and compiled, not run; every run is deferred to the final test run.

## Phase 1: Setup

- [X] T001 Register `backlog.mg_2890.ac01_stale_item_after_zoom` in tests/qt/CMakeLists.txt, with its row in tests/test-audit.tsv

## Phase 2: User Story 1 - A screen reader never reads the wrong note (P1)

**Goal**: proof by identity. **Independent test**: the slot itself.

- [X] T002 [US1] Write the slot `staleItemNeverNamesAnotherNote` in tests/gui/test_layered_roll_accessibility.cpp: zoom of 8 times, time
  scroll, pitch scroll, the note with the cursor, and back (FR-001 to FR-004, SC-001, SC-002)

## Phase 3: Polish

- [X] T003 Compile `mg_studio_tests`, warnings as errors
- [X] T004 Run the new test; if it fails, correct src/gui/pianoroll_accessible.cpp (FR-005; run deferred to the final test run) (met: backlog.mg_2890.ac01_stale_item_after_zoom passed in the gate on 2545c2dbc6, so no correction was needed, judged by the independent reader 2026-12-23)

## Dependencies

T002 before T003.

## Implementation Strategy

One slot, one commit.

## Phase 4: Convergence

- [X] T005 Compare the track of a remembered item as well, in tests/gui/test_layered_roll_accessibility.cpp per FR-002 (partial)
