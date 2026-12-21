# Tasks: An opened MIDI file is titled from its track name or its file name

**Input**: design documents in `specs/1657-mg-1657-studio-song-cli-musician-present-part-2-of-2-part-5/`

**Tests**: written and compiled, not run; every run is deferred to the final test run.

## Phase 1: User Story 1 (P1)

- [X] T001 [US1] Add titleFromFile and the Latin-1 reading to src/midi/song_open.cpp and give openSong the path (FR-001 to FR-004)
- [X] T002 [US1] Pass the path in src/workspace/legacy_import.cpp; remove the own title in src/gui/mainwindow.cpp and correct the comment in mainwindow.h (FR-005)
- [X] T003 [US1] Write the case title in tests/core_standalone/song_open_check.cpp, register backlog.cap_0236.ac05_import_title_from_track_or_stem, and expect the name inside the file in tests/gui/test_develop_idea_task_path.cpp

## Phase 2: Checks

- [X] T004 Compile the touched libraries and tests, warnings as errors
- [x] T005 Run the tests (run deferred to the final test run) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

In order.
