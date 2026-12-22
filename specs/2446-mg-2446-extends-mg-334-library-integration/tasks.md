# Tasks: Open a song folder that is not in the recent list (MG-2446)

**Input**: Design documents from `specs/2446-mg-2446-extends-mg-334-library-integration/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/song-folder-check.md, quickstart.md

**Tests**: requested by the spec (FR-007, test `backlog.r8_173.ac01`).

## Phase 1: Setup

- [X] T001 Declare `FolderKind` (song, inside_song, importable, not_song, missing, not_folder), `SongFolderCheck` (kind, code, sentence, songFolder, importable) and `checkSongFolder(path, markerFile)` in include/midigenesis/workspace/song_folder_check.h (Qt-free; "sentence names folders by last name only")

## Phase 2: Foundational

- [X] T002 Implement `checkSongFolder` in src/workspace/song_folder_check.cpp: missing -> `ws.library.folder_missing`; a file -> `ws.library.not_folder`; marker present -> song; a marker in one of the 8 parents -> `ws.library.inside_song` naming the nearest; else count regular files directly in the folder with an extension `legacyFormatForPath` knows -> `ws.library.importable` (N > 0) or `ws.library.not_song`; sentences as in contracts/song-folder-check.md; never open or lock a song

## Phase 3: User Story 1 - open a folder outside recents (P1)

**Goal**: FR-001, FR-002. **Independent Test**: ac01 part (1).

- [X] T003 [US1] In `cmdLibrary` verb `opened` in src/cli_ws/ws_cli.cpp, run `checkSongFolder(folder, kDatabaseFileName)` before `sightAt`; for a song folder keep the MG-334 path (`recordOpened`)
- [X] T004 [US1] Test part (1) in tests/workspace_qt/mg2446_open_outside_recent.cpp: create two songs, record A opened; record a never-seen song B by folder (first in recents); move A's folder to a new place and record it there: one entry for A's identity, new path, state ok, first in recents, two entries in all

## Phase 4: User Story 2 - wrong folders get a plain answer (P2)

**Goal**: FR-003..FR-006, FR-008. **Independent Test**: ac01 part (2).

- [X] T005 [US2] In src/cli_ws/ws_cli.cpp refuse each wrong kind with its code and sentence: `ws.library.folder_missing` exit 3, the others exit 7; the library file is not written
- [X] T006 [US2] Test part (2) in tests/workspace_qt/mg2446_open_outside_recent.cpp: a folder inside a song (names the song folder), a folder with 2 old project / MIDI files (says 2 and Import), an empty folder, a missing folder, a file: codes, exits, no full path in the output, library file byte-identical; plus the check called directly (core) for the same six kinds
- [X] T007 [US2] Document the new refusals of `library opened` in docs/cli/README.md

## Phase 5: Registration and polish

- [X] T008 Register `mg2446_open_outside_recent` (mg_qt_tests) and the test `backlog.r8_173.ac01` (PASS_REGULAR_EXPRESSION "mg2446_open_outside_recent ac01: OK", RUN_SERIAL, offscreen) in tests/qt/CMakeLists.txt
- [X] T009 Build mg_qt_tests, run `^backlog\.r8_173\.` and the ws CLI library suite; plant the MG-334 behaviour (skip the check) and record that ac01 fails
- [X] T010 Report the open-project dialog wiring (src/gui, slot 8) as a split: the dialog's folder picker calls `checkSongFolder` and shows the sentence; recent entries stay a separate list

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010. US1 and US2 share ws_cli.cpp and the test file, so they run in order.

## Parallel opportunities

T007 (docs) and T010 (report) are independent of the code once T005 is done.

## Implementation strategy

MVP is US1 (the acceptance); US2 makes wrong picks safe on the same path.

## Implementation notes (speckit-implement, 2026-12-22)

- T001-T008 done; MG-334's `recordOpened` was kept unchanged (it already moves an identity's entry to the new path).
- T009: `backlog.r8_173.ac01` and `test_ws_cli_library` passed. Planted control (f): the check skipped in
  `library opened` (MG-334 behaviour): ac01 failed at the first wrong pick.
- T010 split: the open-project dialog (src/gui, slot 8) should call `checkSongFolder(path, kDatabaseFileName)` from its
  folder picker and show `sentence`; recent entries stay a separate list.
