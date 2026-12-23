# Tasks: Closing with Save keeps the song you chose to save

**Input**: Design documents from `specs/4434-mg-4434-close-keeps-the-song/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/save-of-an-unsaved-song.md

**Tests**: asked for by the task; they go the person's way through the window (offscreen), with an offline Compose job.

**Planted faults**: C:/GIT/MidiGenesis-tmp/spec-handover/planted-4434-*.patch, one behaviour each.

## Phase 1: Setup

- [X] T001 Read every caller of a file window in src/gui and list it in specs/4434-mg-4434-close-keeps-the-song/spec.md (FR-010) and research.md (R4)

## Phase 2: The shared way (all stories need it)

- [X] T002 Add `saveSongAskedAbout`, `askAboutShownSong` and `notSavedText` in src/gui/mainwindow.h and src/gui/mainwindow.cpp (FR-001, FR-002, FR-004)
- [X] T003 Use `saveSongAskedAbout` in `askBeforeOtherSong` in src/gui/mainwindow.cpp; its words stay (FR-002; slot songChangedWhileTheFileIsChosen of
  tests/gui/test_other_song_asks.cpp)

## Phase 3: User Story 1 - Closing with Save never loses the first song (P1)

**Goal**: a changed song is never saved or dropped by an answer about the first one. **Independent test**: slots closingKeepsTheSong, questionComesAgain.

- [X] T004 [US1] Tests in tests/gui/test_save_keeps_the_song.cpp: closingKeepsTheSong, closingWithoutAChangeSaves, closingWithoutAFileSaysWhy,
  questionComesAgain (closing; a song without and with a file), chosenFileIsNotTouched
- [X] T005 [US1] `closeEvent` with the shared way in src/gui/mainwindow.cpp (FR-003 to FR-007)

## Phase 4: User Story 2 - File > New saves the song it asked about (P1)

**Goal**: no empty song and no file after a change. **Independent test**: slot newKeepsTheSong.

- [X] T006 [US2] Tests in tests/gui/test_save_keeps_the_song.cpp: newKeepsTheSong, newWithoutAChangeSaves, questionComesAgain (File > New)
- [X] T007 [US2] `newSongCommand` with the shared way in src/gui/mainwindow.cpp; MG-1672's words and code stay for all else (FR-003 to FR-007)

## Phase 5: User Story 3 - The first Save writes the song that was shown (P2)

**Goal**: the star stays when the song changed. **Independent test**: slot firstSaveKeepsTheSong.

- [X] T008 [US3] Tests in tests/gui/test_save_keeps_the_song.cpp: firstSaveKeepsTheSong (menu, button of the Compose page; its second save is
  the one without a change), songWithAFileIsWrittenThere
- [X] T009 [US3] `saveCommand` with the shared way in src/gui/mainwindow.cpp (FR-001, FR-008)

## Phase 6: The other places, guide, proof

- [X] T010 [P] Test in tests/gui/test_save_keeps_the_song.cpp: exportsLeaveTheSongUnsaved (FR-010: the two MIDI exports and the bundle)
- [X] T011 [P] Guide: docs/guides/quickstart.md (FR-009)
- [X] T012 Register backlog.mg_4434.ac01 to ac04 in tests/qt/CMakeLists.txt
- [X] T013 Syntax and warning check of the changed files (`cl /Zs`); no build on this branch
- [ ] T014 Planted faults as patches: the song not compared; closing with its own old order; File > New going on after a refused save; an answer used for
  another song; and the whole old order of closing (planted-4434-old-order.patch). The patches are written and apply; open until the run of T015 has
  shown each one red
- [ ] T015 Targeted run in the integration build: `^(test_save_keeps_the_song|test_new_song_unsaved|test_other_song_asks|test_studio|backlog\.mg_4434\.ac0[1-4])$`
- [X] T016 Converge table in specs/4434-mg-4434-close-keeps-the-song/converge.md

## Dependencies

T001 -> T002 -> T003, T005, T007, T009; T004, T006, T008 and T010 are one file; T012 after the tests; T013 and T014 after the code; T015 needs a build and is
the integrator's; T016 last.

**Parallel**: T010 and T011 touch different files. One agent builds this feature.

## Implementation strategy

US1 alone stops the loss for good. The shared way makes US2, US3 and MG-4349 the same three lines, so they are built together.
