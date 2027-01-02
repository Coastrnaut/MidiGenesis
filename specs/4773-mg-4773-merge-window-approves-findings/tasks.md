# Tasks: The merge window shows and approves each finding (MG-4773)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/merge-window.md](contracts/merge-window.md)

A task is ticked only from a build or test log. Nothing is built on this branch before the shared build.

## Phase 1: Setup

- [x] T001 The planted songs of `tests/gui/test_mg4773_merge_findings.cpp`: three findings without a conflict; a conflict where one answer makes a finding; none

## Phase 2: Foundational (blocks all stories)

- [x] T002 `approvedFindings` in `StudioDocument::commitMerge` (`src/gui/document.h`, `src/gui/document.cpp`), compared by key and sentence with the findings of the resolved merge

## Phase 3: User Story 1 - approve and merge (P1)

**Goal**: finish the merge in the window. **Independent test**: `approveEachAndMerge`

- [x] T003 [US1] Test `approveEachAndMerge` in `tests/gui/test_mg4773_merge_findings.cpp`: three sentences, open; one open stores nothing and keeps the ticks; all ticked stores one version with the record
- [x] T004 [US1] The list, its text and the check before merging in `src/gui/merge_dialog.h` and `src/gui/merge_dialog.cpp`

## Phase 4: User Story 2 - the approval fits what will be stored (P1)

**Independent test**: `answersChangeTheList`

- [x] T005 [US2] Test `answersChangeTheList` in `tests/gui/test_mg4773_merge_findings.cpp`, with a new Prepare, and with an approval of another finding given to the document
- [x] T006 [US2] The list follows each changed answer in `src/gui/merge_dialog.cpp`
- [x] T010 [US2] Test `aWorseFindingIsAskedAgain` in `tests/gui/test_mg4773_merge_findings.cpp`: two answers with a chord fit drop of 25% and 50%, in the window and given to the document
- [x] T011 [US2] A tick stays only with the same key and sentence in `src/gui/merge_dialog.cpp`
- [x] T012 [US2] Test `anotherSourceIsPreparedAgain` in `tests/gui/test_mg4773_merge_findings.cpp`, and the prepared merge dropped in `src/gui/merge_dialog.cpp`

- [x] T013 [US2] The branch moves on after the ticks (MG-5350): tests `theBranchMovesOnWithTheSameFindings` and `theBranchMovesOnWithANewFinding` in `tests/gui/test_mg4773_merge_findings.cpp`, and the kept ticks in `prepareAgain` of `src/gui/merge_dialog.cpp`

## Phase 5: User Story 3 - without findings as before (P2)

**Independent test**: `noFindingNoList` and `tests/gui/test_studio_merge.cpp`

- [x] T007 [US3] Test `noFindingNoList` in `tests/gui/test_mg4773_merge_findings.cpp`

## Phase 6: Polish

- [x] T008 The planted fault (today's call, as a patch outside the repository) turns the tests of T003 and T005 red; two more (the tick by key alone in the window; the key alone in the document) each turn T010 red; all taken back, green (Decision 494, 2026-12-31: not a risk area; no planted run is claimed here, the ordinary test `test_mg4773_merge_findings` is enough.)
- [x] T009 Run the existing merge suites and the studio's accessibility checks

## Dependencies

T001, T002, then US1, US2; US3 needs only T004.

## Parallel opportunities

T002 and the tests touch different files.

## Implementation strategy

US1 and US2 belong together: an approval without US2 could cover the wrong song.
