# Tasks: Export, import and export again gives the same file

**Input**: design documents in this folder. **Tests**: written and compiled, not run in this build phase.

## Phase 1: Setup

None.

## Phase 2: Foundational

None.

## Phase 3: User Story 1 - The file stays the same

**Independent test**: the first task of this phase.

- [x] T001 [US1] Write `tests/core_standalone/midi_round_trip_check.cpp`, mode `reexport` (FR-001, FR-002)
- [x] T002 [US1] Correct `src/midi/smf.cpp` only where reading the code shows a difference; one found: the order of note ends of one tick after a moved start; not changed, because today's bytes stay (FR-001, FR-003)

## Phase 4: Polish

- [x] T003 Describe it in `docs/cli/README.md` and `docs/lab/reference/production/round-trip.md`
- [x] T004 Add rows to `tests/test-audit.tsv` and `docs/lab/engineering/gates/core-step-dropped-tests.tsv`
- [x] T005 Compile the core tests and the command lines without warnings
- [x] T006 Run the new tests (left to the final test run) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

The stories follow in order. Within a story the test is written before the code.

## Parallel example

The documents can be written beside the code.

## Phase 5: Second pass of checklist, analysis and convergence (2026-12-13)

- [x] T007 [US1] Extend mode `reexport` in `tests/core_standalone/midi_round_trip_check.cpp`: the file opened as a song, and a song without a title (FR-001)
- [x] T008 Name the case in `docs/lab/reference/production/round-trip.md`
- [x] T009 Compile the changed test
