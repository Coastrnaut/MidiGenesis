# Tasks: Undo, redo and reject say which notes changed (MG-5376)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/note-difference.md](contracts/note-difference.md)

- [ ] T001 [US1] Test `backlog.mg_5376.ac01_undo_and_redo`: undo and redo against a comparison by other code; no field for an edit [red: without the field]
- [ ] T002 [US2] Test `backlog.mg_5376.ac02_rejected_proposal`: main moved on; dry run; three empty lists; no new version [red: without the field]
- [ ] T003 [US2] Test `backlog.mg_5376.ac03_unreadable_version`: candidate, base and the version before an undo damaged [red: without the field]
- [ ] T004 `rejectDifference(service, base, candidate)` and `noteDifferenceJson` in src/orchestration/restore_difference.cpp
- [ ] T005 [US1] `studio revision show` and its catalogue text (src/cli/studio/studio_branch.cpp)
- [ ] T006 [US2] `studio proposals reject` and its catalogue text (src/cli/studio/studio_proposals.cpp)
- [ ] T007 User path in `cli.locked_song_user_path`: the program is killed after an undo and after a stored change; the released command shows both differences
- [ ] T008 docs/cli/README.md; the generated catalogue with the lists of the branch
- [ ] T009 The planted faults of SC-004 as patches, not run
