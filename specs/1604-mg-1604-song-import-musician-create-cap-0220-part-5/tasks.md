# Tasks: Open a slightly damaged MIDI file and count what was lost

**Input**: design documents in `specs/1604-mg-1604-song-import-musician-create-cap-0220-part-5/`

**Tests**: written and compiled, not run; every run is deferred to the final test run.

## Phase 1: User Story 1 (P1)

- [ ] T001 [US1] Move the event loop of readSmf into one function and write readSmfLenient in src/midi/smf.cpp and include/midigenesis/midi/smf.h (FR-001, FR-002, FR-004, FR-005)
- [ ] T002 [US1] Add OpenOptions and the losses to src/midi/song_open.cpp, with midi.open_note_closed (FR-003)
- [ ] T003 [US1] Add --lenient to validate in src/cli/main.cpp and to import in src/cli_ws/ws_cli.cpp, with the losses in src/workspace/legacy_import.cpp (FR-006)
- [ ] T004 [US1] Write the case lenient in tests/core_standalone/song_open_check.cpp and register backlog.cap_0220.ac05_lenient_import_counts_losses

## Phase 2: User Story 2 (P2)

- [ ] T005 [US2] Ask with importDamagedBox in src/gui/mainwindow.cpp; row in docs/lab/engineering/rounds/round3/ux/capability-map.md (FR-007)
- [ ] T006 [US2] Write tests/gui/test_import_damaged.cpp and register backlog.mg_1604.studio_asks_before_opening_damaged_file in tests/qt/CMakeLists.txt

## Phase 3: Checks

- [ ] T007 Compile the touched libraries and tests, warnings as errors
- [ ] T008 Run the tests (run deferred to the final test run)

## Dependencies

In order.
