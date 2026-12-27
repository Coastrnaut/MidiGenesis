# Tasks: Section clips start with the bend in force

**Input**: design documents in this folder. **Tests**: asked for by the acceptance text; written and compiled, not run in this build phase.

## Phase 1: Setup

No setup task: the folders, targets and test drivers exist.

## Phase 2: Foundational

- [X] T001 Add `ClipStartState` to `include/midigenesis/export/production_midi.h`

## Phase 3: User Story 1 - A clip sounds like the song (P1)

**Independent test**: the first task of this phase.

- [X] T002 [US1] Add the case `clips_bend` (program and bend +200 before the clip, pressure, controller 11, a second track whose bend returned to 0, a third with a bend on the first tick) to `tests/export/smf_contract/smf_contract_tool.cpp`, its expected facts and a planted wrong value; teach `SmfPackClips.cmake` to read `start_state`, bend, pressure and program (FR-001 to FR-006)
- [X] T003 [US1] Carry bend and pressure in `clipSmf` and list them in `stems.json` in `src/export/production_midi.cpp` (FR-001, FR-002, FR-004, FR-007)
- [X] T004 [US1] Check that program and controller handling is unchanged: expected facts of `clips_basic` and `clips_timebase` stay (FR-003, FR-005, FR-006)

## Phase 4: Polish

- [X] T005 Describe the new behaviour in `docs/lab/reference/production/midi-production-export.md`
- [X] T006 Add rows to `tests/test-audit.tsv` and, for `core.` and `cli.` tests, to `docs/lab/engineering/gates/core-step-dropped-tests.tsv`
- [X] T007 Compile `mg_core_tests`, `mg_oracle_smf` without warnings
- [X] T008 Run `export.smf_pack_clips` (left to the final test run) (met: it passed in the gate on 2545c2dbc6, judged by the independent reader 2026-12-23)

## Dependencies

T001 first. Within a story the test is written before the code. The last three tasks follow in order.

## Parallel example

The documents can be written beside the code; they are other files.

## Implementation strategy

One story; it is delivered as a whole.
