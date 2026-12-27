# Tasks: In a song folder a refused edit is told at once, and no waiting edit is lost silently

**Input**: Design documents from `specs/3934-mg-3934-folder-refused-edit-told/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/taken-back.md, quickstart.md

**Tests**: asked for by the ledger (real delay of 500 ms, planted faults), written before the code of their story.

## Phase 1: Setup

- [X] T001 Read `src/workspace/autosave.cpp`, `src/gui/document.cpp` (commitEdit, flushPending, settleStore, onSaveTimer,
  retrySave, undo, redo) and `src/gui/notification_area.cpp`; note any deviation from research.md there

## Phase 2: Foundational

- [X] T002 Extend `tests/core_standalone/workspace_autosave_check.cpp`: `takenBack` after a refusal in `flush` and in `finishAsync`
  (oldest first, the store in progress before the newer ones), empty for every other outcome; `takenBackText` for another
  writer, read only and another code; at most 300 characters of names, then "(+N more)" (FR-003)
- [X] T003 `include/midigenesis/workspace/autosave.h`, `src/workspace/autosave.cpp`: `FlushResult::takenBack`, `refusalReason`,
  `takenBackText`; pointers to this contract in new `amendments/001.md` files of MG-342 and MG-345

## Phase 3: User Story 1 - a locked edit is refused where it was made (P1)

**Goal**: with the real delay, a locked edit is refused at once and costs no valid edit.

**Independent test**: `test_refused_edit_told` `lockedChordAndValidNote`.

- [X] T004 [US1] New `tests/gui/test_refused_edit_told.cpp`, `lockedChordAndValidNote`: main window over a folder with a locked
  section and the normal delay; a chord change in the harmony lane is refused at once and names the section; a note edit within
  500 ms is stored as one version and is there after reopening; the same chord change in a classic song has the same text
  (FR-001, FR-002, FR-009)
- [X] T005 [US1] `tests/gui/test_roll_region_lock.cpp` (MG-3928, once its commits are final): a third run of its matrix over a song
  folder with the 500 ms delay; each refusal names the lock and its reason, the version is unchanged

## Phase 4: User Story 2 - edits that the folder takes back are named (P1)

**Independent test**: `test_refused_edit_told` `anotherWriterTakesEditsBack`.

- [X] T006 [US2] Tests in `tests/gui/test_refused_edit_told.cpp`: `anotherWriterTakesEditsBack` (two edits, by the delay, by Undo and
  by Redo: one notice with both names and "changed elsewhere", nothing undone, the other writer's song is shown, the status is not
  failed); `readOnlyFolderSaysSo`; `undoRefusedByTheFolder`; `failedSaveKeepsEdits` (disk full: edits wait, status failed, no
  taken-back notice; after the fault is gone they are stored; and when another writer came first, the retry takes them back with
  the notice); `closingWhileEditsAreRefused` (the window stays open once, the notice names
  the edit, the next close leaves; research D10) (FR-003 to FR-006, FR-008)
- [X] T007 [US2] `src/gui/document.h`, `src/gui/document.cpp`: signals `editsTakenBack` and `undoRefused`; the first in `settleStore`,
  `flushPending`, `onSaveTimer` and `retrySave`, and in `commitEdit` when more than the caller's edit was taken back; the second in
  `undo` and `redo`, which read the song again after `ws.service.stale`
- [X] T008 [US2] `src/gui/mainwindow.cpp`: show both texts in the status bar

## Phase 5: User Story 3 - a change that changes nothing costs nothing (P1)

**Independent test**: `test_refused_edit_told` `realEditBesideNoChange`.

- [X] T009 [P] [US3] `tests/core_standalone/workspace_autosave_check.cpp`: an edit made while a store without effect is in progress
  stays waiting, the status is unsaved, the delay is armed, and it is stored as one version
- [X] T010 [US3] `tests/gui/test_refused_edit_told.cpp`, `realEditBesideNoChange`: the same in the studio with the writer thread; the
  edit is there after reopening
- [X] T011 [US3] `src/workspace/autosave.cpp`: `finishAsync` keeps the newer edits on `ws.bridge.noop` (FR-007)

## Phase 6: Polish

- [X] T014 [US1] `tests/gui/test_refused_edit_told.cpp`, `changedKeyOverLocks`: a key change over a locked section and over a locked track
  in the window over a song folder, with good edits in the same wait (scenarios 5 and 6; re-check of MG-2213, G1 and G4)
- [X] T012 Configure, build and run the tests of quickstart.md and the other tests of the document and the window that use a song
  folder
- [X] T013 Plant the four faults of quickstart.md one by one, note which test fails, take each back; write `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3934-results.md` (result: 5 of 5 tests of quickstart.md passed, planted faults caught: 3931a by refusedWithoutAQuestion, everyWayAgainstEveryLock, undoInPassage and more; 3934b by anotherWriterTakesEditsBack, readOnlyFolderSaysSo, closingWhileEditsAreRefused; 3934c by workspace_autosave_check.cpp, realEditBesideNoChange; 3934d by changedKeyOverLocks, anotherWriterBehindTheQuestion; 3934e by anotherWriterTakesEditsBack; 3934f by readOnlyFolderSaysSo; the full record moved out of the repository to C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3934-results.md)

## Dependencies

T001 → T002 → T003 → stories. US2 needs T003. US3 needs nothing of US2. T005 waits for MG-3928. T012 and T013 last.

## Parallel opportunities

T009 is in another file than T004, T006 and T010.

## Implementation strategy

Story 3 is the smallest change and stops a silent loss; story 2 follows; story 1 is proof only.
