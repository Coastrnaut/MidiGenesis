# Tasks: Undo, redo and reject say which notes changed (MG-5376)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/note-difference.md](contracts/note-difference.md), [quickstart.md](quickstart.md)

**Tests**: required, written before the code. [red: ...] says without what a test must fail. No new project or package, so there is no setup phase.
A box is ticked from a build or test log, by its path.

## Phase 1: Foundational

- [x] T004 `rejectDifference(service, base, candidate)` and `noteDifferenceJson` in src/orchestration/restore_difference.cpp and include/midigenesis/orchestration/restore_difference.h; "all three always there, also empty"; with an error "before, after, applied and the lists are left out"

## Phase 2: User Story 1 - what an undo or redo changed (P1)

**Independent test**: `backlog.mg_5376.ac01_undo_and_redo`

- [x] T001 [US1] Test `backlog.mg_5376.ac01_undo_and_redo` in tests/cli/studio/reports/note_difference_check.cpp: undo and redo against a comparison by other code; no field for an edit [red: without the field]
- [x] T005 [US1] `studio revision show` and its catalogue text in src/cli/studio/studio_branch.cpp

## Phase 3: User Story 2 - what a rejection turned down (P1)

**Independent test**: `backlog.mg_5376.ac02_rejected_proposal`, `backlog.mg_5376.ac03_unreadable_version`

- [x] T002 [US2] Test `backlog.mg_5376.ac02_rejected_proposal` in the same file: main moved on; dry run; three empty lists; no new version [red: without the field]
- [x] T003 [US2] Test `backlog.mg_5376.ac03_unreadable_version` in the same file: candidate, base and the version before an undo damaged [red: without the field]
- [x] T006 [US2] `studio proposals reject` and its catalogue text in src/cli/studio/studio_proposals.cpp

## Phase 4: Polish

- [x] T007 User path in tests/cli/studio/reports/locked_song_user_path.cpp (`cli.locked_song_user_path`): the program is killed after an undo and after a stored change; the released command shows both differences
- [x] T008 docs/cli/README.md; the generated catalogue with the lists of the branch (once, last)
- [x] T009 The planted faults of SC-004 as patches, not run without the owner's approval (Decision 494, 2026-12-31: not a risk area; no planted run is claimed here, the ordinary test note_difference_check is enough.)

## Dependencies

Tests T001, T002, T003 first (red), then T004 -> T005, T006 -> T007 -> T008. T005 and T006 are in different files and can be done side by side.
MVP: T001, T004, T005.
