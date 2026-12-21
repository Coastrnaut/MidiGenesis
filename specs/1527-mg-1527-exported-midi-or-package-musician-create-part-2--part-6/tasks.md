# Tasks: Chord symbols come back from a MIDI file

**Input**: design documents in this folder. **Tests**: written and compiled, not run in this build phase.

## Phase 1: Setup

None.

## Phase 2: Foundational

None.

## Phase 3: User Story 1 - My chords are still there

**Independent test**: the first task of this phase.

- [x] T001 [US1] Extend `tests/core_standalone/midi_round_trip_check.cpp`, mode `chords`: equal chords, damaged marks, a foreign file (FR-001 to FR-004)
- [x] T002 [US1] Add `include/midigenesis/midi/song_marks.h` and `src/midi/song_marks.cpp` (FR-001, FR-003)
- [x] T003 [US1] Call the reading part in `src/midi/smf.cpp` after the other change of that file is merged (FR-002)
- [x] T004 [US1] Add `--song-marks` to `export`, `midi-export` and `studio export` (FR-001, FR-004)

## Phase 4: Polish

- [x] T005 Describe it in `docs/cli/README.md` and `docs/lab/reference/production/round-trip.md`
- [x] T006 Add rows to `tests/test-audit.tsv` and `docs/lab/engineering/gates/core-step-dropped-tests.tsv`
- [x] T007 Compile the core tests and the command lines without warnings
- [x] T008 Run the new tests (left to the final test run) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

The stories follow in order. Within a story the test is written before the code.

## Parallel example

The documents can be written beside the code.

## Phase 5: Second pass of checklist, analysis and convergence (2026-12-13)

- [x] T009 [US1] Add a chord name of 65 characters to the damaged marks in `tests/core_standalone/midi_round_trip_check.cpp` (FR-003)
- [x] T010 Compile the changed test
