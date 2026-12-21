# Tasks: A low one-voice track is imported as the bass

**Input**: design documents in `specs/2234-mg-2234-song-import-musician-create-cap-0593/`

**Tests**: written and compiled, not run; every run is deferred to the final test run.

## Phase 1: User Story 1 (P1)

- [X] T001 [US1] Write openSong, openSongFile and assignBassByRegister in include/midigenesis/midi/song_open.h and src/midi/song_open.cpp (FR-001 to FR-005)
- [X] T002 [US1] Use them in src/cli/main.cpp, src/gui/mainwindow.cpp, src/workspace/legacy_import.cpp and src/workspace/midi_reimport.cpp (FR-006)
- [X] T003 [US1] Write tests/core_standalone/song_open_check.cpp (case bass_role) and register backlog.cap_0593.ac01_infer_bass_role_from_register in tests/workspace_import.cmake

## Phase 2: Checks

- [X] T004 Compile the touched libraries and tests, warnings as errors
- [x] T005 Run the tests (run deferred to the final test run) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

In order.
