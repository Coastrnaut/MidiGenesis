# Tasks: A refused large MIDI file names its size and the limit

**Input**: design documents in `specs/1601-mg-1601-song-import-musician-create-cap-0220-part-2/`

**Tests**: written and compiled, not run; every run is deferred to the final test run.

## Phase 1: User Story 1 (P1)

- [X] T001 [US1] Write the two numbers into the six messages in src/midi/smf.cpp (FR-001, FR-002, FR-004)
- [X] T002 [US1] Add readMidiFile and isOverLimit to src/midi/song_open.cpp and use them in src/cli/main.cpp, src/workspace/legacy_import.cpp and src/gui/mainwindow.cpp (FR-001, FR-003)
- [X] T003 [US1] Write the case limits in tests/core_standalone/song_open_check.cpp and register backlog.cap_0220.ac02_large_file_limit_named

## Phase 2: User Story 2 (P2)

- [ ] T004 [US2] Measure the reading of 200,000 notes in the same case (FR-005): the check is written and compiled, the measurement is deferred to the final test run

## Phase 3: Checks

- [X] T005 Compile the touched libraries and tests, warnings as errors
- [ ] T006 Run the tests (run deferred to the final test run)

## Dependencies

T001 before T003; T002 before T003.
