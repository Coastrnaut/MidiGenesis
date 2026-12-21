# Tasks: Applied, unverified edit difference (MG-3781)

**Input**: plan.md, spec.md, contracts/applied-difference.md, data-model.md

## Phase 1: User Story 1 - The difference stays after Apply (P1)

- [X] T001 [US1] Offscreen slots `unverifiedEditDifference` (mock drum edit of s2 bars 5-8; Apply; the panel names the section, bars and every changed lane with counts equal to a comparison of the song before and after; the open clause is shown; preparing again keeps it; an undo adds the changed-since line; nothing is written by showing it) and `verifiedEditShowsNoDifference` (an empty clause list and a new song give an empty text) in tests/gui/test_ai_verbs_gui.cpp, registered as `backlog.cap_0247.ac03_unverified_edit_difference` in tests/qt/CMakeLists.txt
- [X] T002 [US1] `appliedDifferenceText(check, base)` per the contract in src/gui/ai_verb_preview.h and src/gui/ai_verb_preview.cpp (the lane lines share the preview's wording)
- [X] T003 [US1] Label `aiVerbDifference`, `differenceText()`; set after a successful Apply, replaced or removed by the next applied edit or song, changed-since line in `refreshSong()`, in src/gui/ai_verb_panel.h and src/gui/ai_verb_panel.cpp
- [X] T004 [US1] The studio shell calls the panel's `refreshSong()` when a song version is published, in src/gui/studio_shell.cpp

## Phase 2: Polish

- [X] T005 Build; run the test, test_ai_verbs_gui, `^governance\.(interface_index|r6_test_honesty)$` and the UX inventory checks; add any required inventory row

## Dependencies

T002 -> T003 -> T001, T004 -> T005. One story; the MVP is the whole feature.
