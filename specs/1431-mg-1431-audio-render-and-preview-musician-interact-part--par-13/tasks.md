# Tasks: See the articulation events before the export

**Input**: design documents in this folder. **Tests**: asked for by the acceptance text; written and compiled, not run in this build phase.

## Phase 1: Setup

No setup task: the folders, targets and test drivers exist.

## Phase 2: Foundational

- [X] T001 Add the recorded event and `articulationPreview` to `include/midigenesis/export/production_midi.h`

## Phase 3: User Story 1 - Check the keyswitches first (P1)

**Independent test**: the first task of this phase.

- [X] T002 [US1] Write `tests/cmake/midi_export_preview.cmake` and register `cli.midi_export.articulation_preview_matches` in `tests/generators/CMakeLists.txt`: keyswitch map, controller map, drum and muted track, counts, equality in both directions against `mg_oracle_smf --dump`, a planted wrong line, a refusal, no new file (FR-001 to FR-007)
- [X] T003 [US1] Record every event where it is made and write the text in `src/export/production_midi.cpp` (FR-001, FR-002, FR-003)
- [X] T004 [US1] Add `--preview` to `src/cli/main.cpp` (FR-004, FR-005, FR-006)

## Phase 4: Polish

- [X] T005 Describe the new behaviour in `docs/cli/README.md` and `docs/lab/reference/production/midi-production-export.md`
- [X] T006 Add rows to `tests/test-audit.tsv` and, for `core.` and `cli.` tests, to `docs/lab/engineering/gates/core-step-dropped-tests.tsv`
- [X] T007 Compile `midigenesis`, `mg_oracle_smf` without warnings
- [x] T008 Run `cli.midi_export.articulation_preview_matches` (left to the final test run) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

T001 first. Within a story the test is written before the code. The last three tasks follow in order.

## Parallel example

The documents can be written beside the code; they are other files.

## Implementation strategy

One story; it is delivered as a whole.
