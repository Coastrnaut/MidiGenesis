# Convergence: MG-4127 coming back from a finding keeps the selected notes

Run 2026-12-23 on fix/studio-faults-2 (tests at 98684d316d; the reader-W fix c62f5441ae is not built yet). Logs in
C:/GIT/MidiGenesis-tmp/spec6-logs/studio-faults-2/: sf2-clean.log (the 18 tests of the branch, all passed), sf2-plant1.log (planted-4127-no-kept-notes),
sf2-plant2.log (planted-4127-no-scope-emit), sf2-plant3.log (planted-4127-force); each plant was reverted afterwards. Tests are
backlog.mg_4127.* unless named; test_finding_audition.cpp holds the slots.

| Item | Where it is met | Test | Gap |
|---|---|---|---|
| FR-001 opening a finding remembers the selected notes, replacing earlier ones | src/gui/studio_shell.cpp:2403-2404 showPlace (`visit(here, true)`); src/shell/view_history.cpp:6-9 | ac01_return_keeps_notes; core.view_history (the replacement, c62f5441ae) | the replacement is not built or run yet (T014) |
| FR-002 back selects the remembered notes that still exist and can be edited | studio_shell.cpp:2386-2390 stepView, pianoroll_raster.cpp:1479 adoptSelection (selectIds over the scene) | ac01, ac02_deleted_note_left_out | none |
| FR-003 a new choice is kept | studio_shell.cpp stepView chosenElse (not among the target's notes, nor among those brought back at the view being left) | ac02 (ChosenElse), us1_ac3_new_choice_kept | none |
| FR-004 a dropped selection is announced | pianoroll_raster.cpp:844 setEditScope | ac03_roll_and_inspector_agree | none |
| FR-005 no song, undo or redo change | stepView calls no document function | ac01, ac02 (song JSON and canRedo equal, test_finding_audition.cpp:244) | none |
| FR-006 view state only, never stored | keptNotes is not in ViewSession (src/shell/view_session.cpp encodes no notes) | by reading | none (by reading) |
| FR-007 rested places remember no notes | view_history.cpp:6-9 (rest timer visits without notesChosen, studio_shell.cpp:351) | core.view_history (view_history_check.cpp:56) | no log on this branch (T017) |
| FR-008 a restored selection is announced | adoptSelection -> handle() emits selectionChanged | ac03 (roll, shared selection and inspector equal after Alt+Left) | none |
| US1/AC1 two notes selected again | as FR-002 | ac01_return_keeps_notes | none |
| US1/AC2 a deleted note left out | as FR-002 | ac02_deleted_note_left_out | none |
| US1/AC3 a new choice kept | as FR-003 | ac02 (ChosenElse), us1_ac3_new_choice_kept | none |
| US1/AC4 scope alone is caught |  | planted-4127-no-kept-notes: ac01, ac02, ac03 fail (sf2-plant1.log); planted-4127-force: ac02, us1_ac3 fail (sf2-plant3.log) | none |
| US2/AC1 roll and shared selection agree | as FR-004 | ac03; planted-4127-no-scope-emit: ac01, ac02, ac03 fail (sf2-plant2.log) | none |
| US2/AC2 same track or multi-track: unchanged | setEditScope keeps the selection when the scope keeps its notes | ac03 (SameTrack) | none |
| SC-001 2 of 2, 1 of 1 after a deletion |  | ac01, ac02 (sf2-clean.log) | none |
| SC-002 0 notes differ while shown |  | ac03 | none |
| SC-003 the planted build is caught |  | sf2-plant1.log, sf2-plant2.log, sf2-plant3.log | none |
| SC-004 0 song changes, 0 undo steps |  | ac01, ac02 | none |
| Edge 1 nothing selected, also after earlier notes | as FR-001 | core.view_history (c62f5441ae); planted-4127-old-notes-kept.patch | not run yet (T014) |
| Edge 2 forward and back again | view_history.cpp back/forward keep keptNotes | core.view_history (view_history_check.cpp:57-58) | no log on this branch (T017) |
| Edge 3 a second finding from the first, two returns | each showPlace records its place; ViewHistory::keptHere tells a note that was brought back from a new choice (fault found while writing the test: the second return selected nothing) | edge3_two_findings_two_returns (planted-4127-second-return-forgets), core.view_history (keptHere) | not run yet (T018) |
| Edge 4 the notes' track deleted | studio_shell.cpp:2373 setActiveTrack refuses a deleted track; selectIds skips missing ids | edge4_deleted_track (planted-4127-deleted-track-view-stays) | not run yet (T019) |
| Edge 5 undo and redo unchanged | as FR-005 | ac01, ac02 | none |
| Edge 6 remembered notes stay until a finding is opened again | view_history.cpp:6-9 | core.view_history | not run yet (T014) |

Open: T014 (the reader-W fix, with planted-4127-old-notes-kept.patch), T017 (core.view_history in a named log), T018 and
T019 (two edge cases, their tests are written and not run). Not met until those runs.
