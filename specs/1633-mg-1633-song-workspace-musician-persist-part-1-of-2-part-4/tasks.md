# Tasks: Offer to prepare a stale edit again on the current song

**Input**: design documents in `specs/1633-mg-1633-song-workspace-musician-persist-part-1-of-2-part-4/`

**Tests**: written and compiled, not run; every run is deferred to the final test run.

## Phase 1: Setup

- [X] T001 Register the core check `backlog.cap_0228.ac04_disjoint_stale_edit_rebased` in tests/workspace/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Write tests/workspace/stale_edit/stale_reapply_check.cpp: same notes on the current song with the other edit kept;
  a reused track number; one version only on accept; each refusal of contracts/reapplication.md; a clash the part already had
- [X] T003 Add `Reapplication` and `prepareReapplication` to include/midigenesis/workspace/stale_edit.h and
  src/workspace/stale_edit.cpp (FR-002, FR-003, FR-009)

## Phase 3: User Story 1 - Keep a good part after an unrelated edit (P1)

**Independent test**: propose, edit another track, accept (refused), prepare, accept, undo.

- [X] T004 [US1] Add the button, the staged part, the report and the history text to src/gui/develop_idea_panel.h and .cpp
  (FR-001, FR-003 to FR-008)
- [X] T005 [US1] Add the slot `staleEditPreparedAgain` to tests/gui/test_develop_idea_task_path.cpp

## Phase 4: User Story 2 - No offer when it would not be the same music (P1)

**Independent test**: overlapping edits show no button.

- [X] T006 [US2] Show the button only while the check succeeds and the project is writable; give the reason when the offer
  goes away, in src/gui/develop_idea_panel.cpp (FR-002, FR-007)
- [X] T007 [US2] Add the slot `noOfferWhenOverlapping` to tests/gui/test_develop_idea_task_path.cpp: chord in the bars, hook
  note, own bass track, offer withdrawn by a later edit

- [X] T010 [US1] Use version numbers in the history text and the report (`StudioDocument::HistoryEntry` gives the number), and
  adapt `staleEditPreparedAgain` (FR-004, FR-006)
- [X] T011 [US2] Name tracks and sections as the studio shows them in the reasons of `prepareReapplication`, with checks in
  tests/workspace/stale_edit/stale_reapply_check.cpp (FR-007)

## Phase 5: Polish

- [X] T008 Compile the touched targets, warnings as errors
- [x] T009 Run the new and extended tests (run deferred to the final test run) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

T001 and T003 before T002 compiles; T003 before T004 and T006; T004 before T005 and T007.

## Implementation Strategy

User Story 1 and 2 ship together: the offer is only safe with its refusals.

## Phase 6: Convergence

- [X] T012 Call a changed meter or tempo "meter or tempo" in the reasons of src/workspace/stale_edit.cpp; a tempo edit was called "meter" per FR-007 (partial)
- [X] T013 Plant a tempo change and a meter change in the part's bars in tests/workspace/stale_edit/stale_reapply_check.cpp per SC-003, US2/AC1 (partial)

## Phase 7: Convergence

- [X] T014 Add the slot `noOfferWhenReadOnly` to tests/gui/test_develop_idea_task_path.cpp: a window that can only read the project per FR-002 (partial)
- [X] T015 Plant a clash that only the current song has in tests/workspace/stale_edit/stale_reapply_check.cpp `clashes` per FR-002 (partial)
- [X] T016 Read both version numbers from the first 80 characters of the history text in tests/gui/test_develop_idea_task_path.cpp per FR-006 (partial)
