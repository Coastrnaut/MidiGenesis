# Tasks: Import, Open, Compose and New say so when the song was not replaced

**Input**: Design documents from `specs/3935-mg-3935-load-song-reports-refusal/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/song-not-replaced.md, quickstart.md; MG-3934 in the same branch

**Tests**: asked for by the ledger (real delay of 500 ms, planted fault), written before the code of their story.

## Phase 1: Setup

- [x] T001 Read `StudioDocument::loadSong` and its callers in `src/gui/mainwindow.cpp` and `src/gui/document.cpp`, the end of a Compose
  job, `src/gui/simple_compose_page.cpp` and `src/gui/notification_area.cpp`; note any deviation from research.md there

## Phase 2: Foundational

- [x] T002 `src/gui/document.h`, `src/gui/document.cpp`: `loadSong` returns a `Status` after the folder has answered (research D1 to
  D3); `recover` returns it (D9)

## Phase 3: User Story 1 - the command says that the song was not replaced (P1)

**Goal**: five commands, one truth.

**Independent test**: `test_song_not_replaced` `fiveCommandsOnALockedSong`.

- [x] T003 [US1] New `tests/gui/test_song_not_replaced.cpp`: `fiveCommandsOnALockedSong` (Import MIDI, song text, library, Compose and
  New, each with the normal delay: text as in the contract, song, version, undo steps, project path and import report as before, `songLoaded` not
  emitted, no notice of success, not ok to the caller), `fiveCommandsWithoutLocks` and `fiveCommandsOnAClassicSong` (replaced, success
  text), `waitingEditsAndOtherWriters` (waiting edits are stored first; another writer; read only; an equal song gives no new version)
- [x] T004 [US1] `src/gui/mainwindow.h`, `src/gui/mainwindow.cpp`: one helper `replaceSong` for the five commands that gives the texts of the
  contract; success text, `detachPath` and tool tip only on success; `newSongCommand` returns a `Status`
- [x] T005 [US1] `tests/gui/test_document_workspace.cpp`, `refusedSongIsNotAnnounced`: refused at once also with a delay (research D8);
  `specs/1562-mg-1562-piano-roll-musician-guard/amendments/`: a pointer

## Phase 4: User Story 2 - a composed song is not thrown away (P1)

**Independent test**: `test_song_not_replaced` `composedSongIsKept`.

- [x] T006 [P] [US2] `tests/core_standalone/shell_simple_check.cpp`: state `Kept` as in data-model.md;
  `tests/core_standalone/shell_notifications_check.cpp`: `replace` does not count, `composedSongKeptNotice`
- [x] T007 [US2] `include/midigenesis/shell/simple.h`, `src/shell/simple.cpp`, `include/midigenesis/shell/notifications.h`,
  `src/shell/notifications.cpp`: state, `notReplaced`, `used`, `replace`, notice
- [x] T008 [US2] `tests/gui/test_song_not_replaced.cpp`, `composedSongIsKept`: refused, used while locked (refused again, kept), used after
  unlocking from the notice and from the page by keyboard; the same notes, one composition; the page offers no export while
  kept; a later composition takes its place; a cancelled one does not; `classicWindowPromisesNothing`
- [x] T009 [US2] `src/gui/mainwindow.h`, `src/gui/mainwindow.cpp`: the kept song, `useComposedSong`, signals for the page
- [x] T010 [US2] `src/gui/simple_compose_page.h`, `src/gui/simple_compose_page.cpp`, `src/gui/notification_area.cpp`: page and button

## Phase 5: User Story 3 - a failed save is told as a failed save (P2)

**Independent test**: `test_song_not_replaced` `failedStoreIsNotImported`.

- [x] T011 [US3] `tests/gui/test_song_not_replaced.cpp`, `failedStoreIsNotImported`: planted I/O fault during an import: "not stored" with the
  reason, never "Imported", the old song on screen; the repeated import succeeds after the fault

## Phase 6: Polish

- [X] T012 Configure, build and run the tests of quickstart.md and the tests that call `loadSong`
- [X] T013 Plant the fault of quickstart.md, note which tests fail, take it back; write `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3935-results.md` (result: 10 of 10 tests of quickstart.md passed, planted faults caught: 3935 by fiveCommandsOnALockedSong, waitingEditsAndOtherWriters, readOnlyFolder and more; the full record moved out of the repository to C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3935-results.md)

## Dependencies

T001 → T002 → T004. T006 → T007 → T009 → T010. T011 needs T004. T012 and T013 last.

## Parallel opportunities

T006 is in other files than T003 and T005.

## Implementation strategy

Story 1 ends the false "Imported" and is worth shipping alone; story 2 saves the composed song; story 3 needs no code of its own.
