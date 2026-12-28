# Tasks: A recording belongs to its song

**Input**: Design documents from `specs/4499-mg-4499-a-recording-belongs-to-its-song/`

**Prerequisites**: plan.md, spec.md, research.md, contracts/words.md; MG-4461 built (its question)

**Tests**: asked for; they record with the mock MIDI input and use the window's own ways to open. Planted faults: the table in quickstart.md.

## Phase 1: Setup

- [ ] T001 Show the fault: slots otherSongEndsTheArm and keepNeverWritesIntoAnotherSong in tests/gui/test_recording_belongs_to_song.cpp (two project files whose tracks have the
  same numbers; arm, record, open the second one) are red on today's code. If they are green, stop and report

## Phase 2: Foundation

- [ ] T002 `songNumber()` in src/gui/document.h; the recorder notes song, title, track and tempo map in src/gui/midi_recorder.h and src/gui/midi_recorder.cpp

## Phase 3: User Story 2 - No track of the new song is armed by itself (P1)

**Goal**: another song ends the arm. **Independent test**: slots otherSongEndsTheArm, sameSongKeepsTheArm.

- [ ] T003 [US2] Slot sameSongKeepsTheArm in tests/gui/test_recording_belongs_to_song.cpp
- [ ] T004 [US2] End the arm on `songLoaded` and `projectOpened`; nothing on `changed` while another song is coming, in src/gui/midi_recorder.cpp (FR-005)

## Phase 4: User Story 3 - Keep never writes into another song (P1)

**Goal**: notes reach only their own song. **Independent test**: slots keepNeverWritesIntoAnotherSong, backInTheSongKeepWorks.

- [ ] T005 [US3] Slots backInTheSongKeepWorks, takeGoesToItsOwnTrack, notesFollowTheirOwnTempo, composedSongWaitsForTheTake in tests/gui/test_recording_belongs_to_song.cpp
- [ ] T006 [US3] `keep()` compares the song and uses the take's track; `stop()`, `ppq()` and the preview use the noted map, in src/gui/midi_recorder.cpp (FR-006, FR-007)
- [ ] T007 [P] [US3] First line of the review window in src/gui/take_review_dialog.cpp (contracts/words.md)
- [ ] T008 [US3] `placeComposedSong()` keeps the composed song while the recorder is busy, in src/gui/mainwindow.cpp (FR-008)

## Phase 5: User Story 1 - Opening another song asks about the recording first (P1)

**Goal**: no way to open takes a recording away without an answer. **Independent test**: slots everyWayAsksAboutTheTake, goBackOpensNothing.

- [ ] T009 [US1] Slots everyWayAsksAboutTheTake, keptTakeThenSongQuestion, theQuestionNamesNotesAndTrack, runningTakeStopsThenAsks, emptyTakeAsksNothing,
  goBackOpensNothing, refusedKeepOpensNothing, noTakeAsksAsBefore in tests/gui/test_recording_belongs_to_song.cpp
- [ ] T010 [US1] The purpose "opening" of `mayLoseRecordedTake()`; `askBeforeOtherSong()`, `newSongCommand()` and `useComposedSong()` call it, in src/gui/mainwindow.h and
  src/gui/mainwindow.cpp (FR-001 to FR-004, FR-009)
- [ ] T011 [US1] `askForOtherSong()` calls the window's question for every song; `load()` in a song folder too, `attachWorkspace()` not when a folder is attached, in
  src/gui/document.cpp (FR-001)

## Phase 6: Guide and proof

- [ ] T012 [P] docs/guides/professional.md, beside the paragraph of MG-4461: a recording belongs to its song, opening asks, the arm ends (FR-010)
- [ ] T013 Register backlog.mg_4499.ac01 to ac04 (SC-001 to SC-004) in tests/qt/CMakeLists.txt
- [ ] T014 Apply each planted fault of quickstart.md in turn; exactly the named slot is red
- [ ] T015 Targeted run: the line in quickstart.md

## Dependencies

T001, T002, then US2, US3, US1. US1 uses the refusal of US3. T007 and T012 stand alone.

## Parallel

T007 beside T006; T012 beside any task.

## Implementation strategy

US2 and US3 first: they stop a wrong write even on a way nobody thought of. US1 adds the question.

## State when built (2026-12-28; the boxes are ticked from outside)

- Done: T001 (red-3ac820748b.txt), T003 to T006, T008 to T013, T015. T002: the recorder of MG-5279 notes song and track already; the tempo map was added.
- Not needed: T007, because MG-5279's review window names track and song. The slot takeGoesToItsOwnTrack is MG-5279's keptAfterArmingAnother; backInTheSongKeepWorks is
  part of keepNeverWritesIntoAnotherSong.
- Not run: T014. The planted faults wait for the owner's yes.

- [ ] T016 [US3] Store the composed song in the open song folder first and refuse a second Compose (FR-008 as of 2026-12-28), in src/gui/document.cpp, src/gui/mainwindow.cpp,
  src/gui/simple_compose_page.cpp and src/shell/notifications.cpp; slots composedSongWaitsForTheTake, secondComposeWhileOneIsMade, folderThatCantBeWrittenSaysSo

## After the outside reading of 187e4bdc9d (docs/lab/macos.md, 2026-12-28 15:05 EST)

- [ ] T017 [US2] F1: the arm ends on a branch that shows another song (src/gui/midi_recorder.cpp); slot branchWithAnotherSongEndsTheArm, [red-187e4bdc9d.txt](red-187e4bdc9d.txt)
- [ ] T018 [US3] F2: two compositions under way are both kept (src/gui/mainwindow.cpp, src/gui/notification_area.cpp); slot twoUnderWayAreBothKept, red there, too
- [ ] T019 F3 to F7: FR-008, the criteria, "Nothing was opened.", the row "composed song" left out, spec.md, plan.md, contracts/words.md; slots keptThenCancelDoesntSayUnchanged (red first), lockedTrackStillSaysWhereTheSongIs
