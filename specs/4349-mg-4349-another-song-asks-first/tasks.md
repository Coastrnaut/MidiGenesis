# Tasks: Another song asks first when the song in the window is unsaved

**Input**: Design documents from `specs/4349-mg-4349-another-song-asks-first/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/other-song-question.md

**Tests**: asked for by the task; they go through the window (offscreen), with mock replies only.

**Logs**: C:/GIT/MidiGenesis-tmp/spec6-logs/mg4349/. **Planted faults**: C:/GIT/MidiGenesis-tmp/spec-handover/planted-4349-*.patch.

## Phase 1: Reproduction on unchanged product code

- [X] T001 Write tests/gui/test_other_song_asks.cpp with the 8 ways of FR-001, answered with Cancel, and the two folder-song cases of
  FR-009; build it on the unchanged code and keep the red log; a way that does not lose the song is taken out of spec.md. Done 2026-12-23
  07:32: 8 of 8 ways replaced the song with 0 questions, 40 of 55 results red, and a folder song showed the project although it was not
  stored; log 03-red-unchanged.log (src as in 88736bf494 but for the schema repair 4a6814ace5, without which no window starts)

## Phase 2: The door (all stories need it)

- [X] T002 Add the question hook, `askForOtherSong()` and its use in `load` and `attachWorkspace`, and the journal rule in src/gui/document.h and src/gui/document.cpp
- [X] T003 Add `askBeforeOtherSong` (true words, asked again when the song changed, codes of the contract) and set the hook in
  src/gui/mainwindow.h and src/gui/mainwindow.cpp; `askAboutUnsavedSong` keeps code and words for Import MIDI and song texts

## Phase 3: User Story 1 - Cancel keeps my song (P1)

**Goal**: on every way, Cancel leaves everything as it was. **Independent test**: slot cancelKeepsTheSong.

- [X] T004 [US1] `openProject` and `openLibraryEntry` say that nothing was opened; the bundle asks, in src/gui/mainwindow.cpp
- [X] T005 [P] [US1] The cancelled recent song in src/gui/start_screen.cpp
- [X] T006 [P] [US1] No folder before the question, the draft kept, in src/gui/quick_start_wizard.cpp
- [X] T007 [US1] Tests in tests/gui/test_other_song_asks.cpp: no question for a saved song, Escape and default button, the question
  asked again when the song changes (FR-006, FR-007, FR-008), no folder after Cancel in New song... (FR-013)

## Phase 4: User Story 2 - Save first, then go on (P1)

**Goal**: the file holds the song before the other one is shown. **Independent test**: slots saveStoresTheSongFirst, failedSaveStopsTheWay.

- [X] T008 [US2] Tests in tests/gui/test_other_song_asks.cpp for the 8 ways: Save with a good file, a file that cannot be written, no
  file chosen, a song that changes while the file is chosen

## Phase 5: User Story 4 - A paid AI song is not lost by the question (P1)

**Goal**: the AI's song is on disk before the question. **Independent test**: slot keptAiSongCanBeOpened.

- [X] T009 [US4] `StudioDocument::writeSongFolder` in src/gui/document.h and src/gui/document.cpp; `storeChartSong` writes with it, then opens; `StoredSong`, signal `songKept` in
  src/gui/ai_new_song_window.h and src/gui/ai_new_song_window.cpp
- [X] T010 [US4] Recent songs, status bar and notice for a kept song, both AI ways, in src/gui/studio_shell.h and src/gui/studio_shell.cpp
- [X] T011 [US4] Tests in tests/gui/test_other_song_asks.cpp: after Cancel the folder holds every note of the reply and names the model, the
  recent songs list it and it opens; a folder that cannot be made asks nothing and keeps the reply

## Phase 6: User Story 3 - Discard tells the truth (P2)

**Goal**: what the question says about Undo is what Undo does. **Independent test**: slot discardSaysTheTruth.

- [X] T012 [US3] Tests in tests/gui/test_other_song_asks.cpp for the 8 ways and Import MIDI: words, Undo, journal after Discard; another
  window's journal stays; a folder that cannot be opened after Discard leaves the song

## Phase 7: Folder song, guide, proof

- [X] T013 `load` in a song folder uses `loadSong` in src/gui/document.cpp (FR-009; tests from T001)
- [X] T014 [P] Guide: docs/guides/quickstart.md and docs/guides/troubleshooting.md (FR-014)
- [X] T015 Register backlog.mg_4349.ac01 to ac05 in tests/qt/CMakeLists.txt
- [X] T016 Targeted run: the new test, every test that opens a song in a window, and the CLI and MCP suites are not touched. Done 09:01 on
  the final code: 82 of 86 passed (18-touched-final.log); the other 4 are not from this feature (converge.md, Not covered)
- [X] T017 Planted faults, each as a patch and each shown red: today's `load` without the door; `attachWorkspace` without the door; the
  words always promising Undo; the save result ignored; the AI's song stored after the question; the journal cleared on Cancel; the
  bundle not asking; the answer used for a changed song; the folder song by `commitEdit`; another window's
  journal deleted; the journal kept after Discard. Done 08:18 to 08:33: 11 of 11 red (10-plants.log, plant-<name>.log); 09:03: 2 of 2 for T019 red
  (19-plants-new-song.log)
- [X] T019 The empty song of File > New after a saved song is not asked about; after Discard it is (FR-007), in
  src/gui/mainwindow.h, src/gui/mainwindow.cpp and tests/gui/test_other_song_asks.cpp (found by test_studio, which opens a project
  after File > New)
- [X] T018 Converge table in specs/4349-mg-4349-another-song-asks-first/converge.md

## Phase 8: Repairs after the second reading (reader KK, 2026-12-23)

- [X] T020 [US2] The file for Save is chosen first and the song compared before anything is written (FR-008), in src/gui/mainwindow.cpp; the
  slot songChangedWhileTheFileIsChosen checks that no file was written, the star and the journal stay, Undo gives the first song and the next
  way asks again; planted fault planted-4349-changed-song-saved.patch makes this slot fail (reader PL, 2026-12-24: plant log spec-handover/MG-4349-plants-run-2026-12-24/planted-4349-changed-song-saved-2026-12-24.log: test_other_song_asks and backlog.mg_4349.ac02 fail; baseline-94c10bf8.log 6 of 6 passed)
- [X] T021 [P] [US4] Slot keptAiSongCanBeOpened also with a failed Save (FR-010); planted fault planted-4349-failed-save-forgets-ai-song.patch;
  slot cancelKeepsTheSong also checks that the window says that nothing was opened (FR-003) (reader PL, 2026-12-24: plant log spec-handover/MG-4349-plants-run-2026-12-24/planted-4349-failed-save-forgets-ai-song.log: only keptAiSongCanBeOpened's two "Save fails" rows fail; baseline-94c10bf8.log 6 of 6 passed)

## Dependencies

T001 -> T002 -> T003 -> T004 to T006 -> T007, T008, T012; T002 -> T009 -> T010 -> T011; T013 after T001; T015 to T018 last.

**Parallel**: T005, T006 and T014 touch different files. One agent builds this feature, so the marks only show independence.

## Implementation strategy

US1 alone already stops the loss. US2, US4 and US3 are the same door with the other answers, so they are built in one build.
