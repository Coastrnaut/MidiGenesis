# Tasks: A composed song goes only into the song it was made for (MG-4843)

**Input**: Design documents from `/specs/4843-mg-4843-composed-song-for-its-song/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/kept-song.md, quickstart.md

**Tests**: requested (SC-004: with a planted fault)

## Phase 1: Setup

- [x] T001 Confirm that every Compose route starts through `startComposeJob` in src/gui/mainwindow.cpp

## Phase 2: Foundational

- [x] T002 `openedSong()` in src/gui/document.h; `ComposePlace` and `composePlace()` in src/gui/mainwindow.h and src/gui/mainwindow.cpp

## Phase 3: User Story 1 - The open song stays (P1)

**Goal**: no other song is touched. **Independent test**: `^backlog\.mg_4843\.(another|new|an_edit)`

- [x] T003 [US1] Tests another_folder, another_project, new_song, another_branch, an_edit in tests/gui/test_mg4843_song_for_its_song.cpp
- [x] T004 [US1] Note the place at the start and compare it at the end of the job (song or folder, branch, version) in src/gui/mainwindow.cpp

## Phase 4: User Story 2 - The composed song is kept (P1)

**Goal**: it is named, offered and usable in both layouts. **Independent test**: `backlog.mg_4843.classic_layout`

- [x] T005 [US2] One step `keepComposedSong` for a refused and for a misplaced song, in both layouts, in src/gui/mainwindow.cpp
- [x] T006 [US2] Generate > "Use the composed song" in src/gui/mainwindow.cpp, src/shell/levels.cpp, src/shell/palette.cpp and resources/ux/ia-catalogue.json
- [x] T007 [US2] The question before another unsaved project is replaced, in `useComposedSong`, src/gui/mainwindow.cpp
- [x] T008 [US2] Test classic_layout in tests/gui/test_mg4843_song_for_its_song.cpp; the classic case of tests/gui/test_song_not_replaced.cpp and tests/gui/test_mg4802_paid_plan_kept.cpp

## Phase 5: User Story 3 - Unchanged stays quick (P2)

**Goal**: as before. **Independent test**: `backlog.mg_4843.unchanged_song`

- [x] T009 [US3] Test unchanged_song, with a save under a name while the job runs, in tests/gui/test_mg4843_song_for_its_song.cpp

## Phase 6: Polish

- [x] T010 Register the tests in tests/qt/CMakeLists.txt; the guide line in docs/guides/troubleshooting.md. Merge distance, measured on 2026-12-27: MG-4441 is on feat/mg-4434-close-keeps-the-song (0b9648ae67) and not in this branch. The common commit is 16b7b6c742; that branch is 36 commits ahead of it. A merge conflicts in 8 files, among them src/gui/mainwindow.cpp in 10 places: the calls of `startProviderComposeJob` differ in one argument; the place where the song is put in is not touched by both.
- [x] T013 [US2] The text for the same song that was opened again, in src/gui/mainwindow.cpp; test same_song_opened_again
- [x] T011 Build; run `^backlog\.mg_4843\.`, test_song_not_replaced, test_save_keeps_the_song and the area tests
- [x] T012 Planted fault of quickstart.md, red, then restored

## Dependencies

T001 → T002 → T004 → T005 → T006, T007. Tests T003, T008, T009 beside the code. T010 to T012 last.

Parallel: T003 beside T004 (other files).

## Implementation Strategy

US1 with US2 is the smallest useful step: a song that is not placed must be kept.

## Phase 7: Convergence

- [x] T014 Build and run backlog.mg_4843.compose_ends_during_a_run (tests/gui/test_run_controls_stop_sends.cpp): the song is kept and the session goes on, per FR-009 and US1/AC6 (partial)
- [x] T015 Plant the fault of the sixth case (quickstart.md), red, then restored, per SC-004 (partial)
