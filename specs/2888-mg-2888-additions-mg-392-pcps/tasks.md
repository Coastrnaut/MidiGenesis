# Tasks: A set range of bars keeps the chosen notes (MG-2888)

**Input**: Design documents from `specs/2888-mg-2888-additions-mg-392-pcps/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/selection.md

**Tests**: asked for by the spec (SC-001 to SC-004).

## Phase 1: Setup

- [x] T001 Set up a timeline and a roll with one shared selection in tests/gui/test_mg2888_range_keeps_selection.cpp, in both orders (SC-003)

## Phase 2: Foundational

- [x] T002 Add choose, renew and the choice number in include/midigenesis/timeline/selection.h and src/timeline/selection.cpp (FR-001, FR-003)

## Phase 3: User Story 1 - The next key edits the note I chose (P1)

**Goal**: one note chosen, one note changed. **Independent test**: `oneNoteStaysChosen`, `deleteTakesOneNote`

- [x] T003 [US1] Test two edits, undo, redo and Delete in tests/gui/test_mg2888_range_keeps_selection.cpp (FR-001, FR-006, SC-001)
- [x] T004 [US1] Renew the range in src/gui/timeline_view.cpp; select only for a new choice in src/gui/pianoroll_edit.cpp (FR-001, FR-006)

## Phase 4: User Story 2 - The whole range stays chosen when I chose it (P1)

**Goal**: a chosen range selects and stays. **Independent test**: `wholeRangeStaysChosen`, `choosingTheRangeAgain`, `aSectionTwice`, `theRangeGoes`, `theWindowShowsTheRange`

- [x] T005 [US2] Test the whole range, the same range again, a smaller one, a section over two tracks, a removed range, and inspector and AI actions in the real window in tests/gui/test_mg2888_range_keeps_selection.cpp (FR-002, FR-003, FR-004, FR-007, SC-002)
- [x] T006 [US2] Choose in src/gui/timeline_view.cpp, src/gui/task_event_strip.cpp and src/gui/studio_shell.cpp; empty the shared notes in src/timeline/selection.cpp (FR-002, FR-003, FR-007)

## Phase 5: User Story 3 - Another branch (P2)

**Goal**: the chosen note stays. **Independent test**: `anotherBranchKeepsTheNote`

- [x] T007 [US3] Renew in src/timeline/selection_carry.cpp and test it in tests/gui/test_mg2888_range_keeps_selection.cpp (FR-005)

## Phase 6: Polish

- [x] T008 Run the tests with each planted fault (three patches outside the repository) and without it (SC-004) (Decision 494, 2026-12-31: not a risk area; no planted run is claimed here, the ordinary test `test_mg2888_range_keeps_selection` is enough.)
- [x] T009 Run the neighbouring suites: roll, timeline, branch switch, shared version, tabs (FR-006)
- [x] T010 Renew the generated lists in a separate last commit

## Dependencies

T001 and T002 before T003 to T007. T008 to T010 come last.

## Parallel example

T006 and T007 are in different source files.

## Implementation strategy

Stories 1 and 2 together: the first without the second would lose the range's own selection.
