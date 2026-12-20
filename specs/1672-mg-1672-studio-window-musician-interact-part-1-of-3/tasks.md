# Tasks: New song asks before replacing unsaved changes

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/new-song-question.md](contracts/new-song-question.md)
**Tests**: requested by the spec (SC-003).

## Phase 1: Setup

- [X] T001 Confirm `tests/gui/test_*.cpp` files are globbed into mg_studio_tests by tests/qt/CMakeLists.txt, so a new test file needs only a reconfigure

## Phase 2: Foundational

- [X] T002 Add `void setNewSongDecider(std::function<int()> f)` and a member `newSongDecider_` to src/gui/mainwindow.h in a separate MG-1672 block (answers "0 Save, 1 Discard, 2 Cancel; other values = Cancel")

## Phase 3: User Story 1 - Do not lose my changes when I start a new song (P1)

**Goal**: File > New never replaces unsaved changes without an answer.
**Independent test**: `backlog.cap_0240.ac01_new_song_asks_to_save`.

- [X] T003 [US1] Write tests/gui/test_new_song_unsaved.cpp with slot `newSongAsksToSave`: a clean song starts New with no question; a dirty song asks once; Cancel keeps the song and shows "Nothing changed: the song is as it was."; Discard gives an empty song and Undo restores the earlier one; Save on a song with a file path writes it (the file's content changes) then starts the empty song; Save that fails keeps the song (unwritable path)
- [X] T004 [US1] In src/gui/mainwindow.cpp `newSongCommand`, add the unattached-dirty block before the empty-song step: call the decider; Cancel -> status message, return; Save -> `saveCommand()`, return with the same status message when it fails; Discard -> continue
- [X] T005 [US1] Set the default decider in src/gui/mainwindow.cpp: a QMessageBox `newSongUnsavedBox`, title "New song", text "The song has unsaved changes.", buttons Save (default), Discard, Cancel (Escape)
- [X] T006 [US1] Register `backlog.cap_0240.ac01_new_song_asks_to_save` = `mg_studio_tests test_new_song_unsaved newSongAsksToSave` with RESOURCE_LOCK qt-offscreen, TIMEOUT 300 and the offscreen ENVIRONMENT in tests/qt/CMakeLists.txt

## Phase 4: Polish

- [X] T007 Reconfigure, build `mg_studio_tests` through the build token and run `backlog\.cap_0240\.ac01|test_new_song_unsaved` (offscreen) through the test token; pass

## Dependencies

T001 -> T002 -> T004 -> T005 -> T003 -> T006 -> T007 (one file each step; no parallel work).

## Implementation strategy

MVP = User Story 1 (the whole feature).
