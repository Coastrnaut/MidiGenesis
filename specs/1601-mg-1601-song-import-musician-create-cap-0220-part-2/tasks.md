# Tasks: A refused large MIDI file names its size and the limit

**Input**: design documents in `specs/1601-mg-1601-song-import-musician-create-cap-0220-part-2/`

**Tests**: requested by the ledger acceptance; the runs are recorded in quickstart.md.

## Phase 1: User Story 1 (P1)

- [X] T001 [US1] Write the two numbers into the six messages in src/midi/smf.cpp (FR-001, FR-002, FR-004)
- [X] T002 [US1] Add readMidiFile and isOverLimit to src/midi/song_open.cpp and use them in src/cli/main.cpp, src/workspace/legacy_import.cpp and src/gui/mainwindow.cpp (FR-001, FR-003)
- [X] T003 [US1] Write the case limits in tests/core_standalone/song_open_check.cpp and register backlog.cap_0220.ac02_large_file_limit_named

## Phase 2: User Story 2 (P2)

- [X] T004 [US2] Measure the reading of 200,000 notes in the same case (FR-005)

## Phase 3: Checks

- [X] T005 Compile the touched libraries and tests, warnings as errors
- [ ] T006 Run the tests and the fail check, record both in quickstart.md
- [X] T007 [US1] The events refusal names the number counted and the limit, src/midi/smf.cpp and tests/core_standalone/song_open_check.cpp (FR-001)

## Dependencies

T001 before T003; T002 before T003.
