# Tasks: A single-track MIDI file for hardware

**Input**: design documents in this folder. **Tests**: asked for by the acceptance text; written and compiled, not run in this build phase.

## Phase 1: Setup

No setup task: the folders, targets and test drivers exist.

## Phase 2: Foundational

- [X] T001 Declare `joinTracks` in `include/midigenesis/midi/smf.h`

## Phase 3: User Story 1 - A file for a hardware player (P1)

**Independent test**: the first task of this phase.

- [X] T002 [US1] Write `tests/core_standalone/midi_format0_check.cpp` (`core.midi_format0`): hand-written tracks, one shared channel without and with a swap, names, end marker (FR-001 to FR-004, FR-007)
- [X] T003 [US1] Write `tests/cmake/export_format0.cmake` (`cli.export_format0`): one track counted in the bytes, notes compared with the independent reader, manifest entry, refusal leaves nothing, default bundle equal (FR-001, FR-002, FR-004, FR-005, FR-006)
- [X] T004 [US1] Implement `joinTracks` in `src/midi/smf.cpp` (FR-001 to FR-004)
- [X] T005 [US1] Add `format0Midi` to `BundleOptions` and write the file in `src/export/package.cpp`; add `--format-0` to `src/cli/main.cpp` (FR-001, FR-005, FR-006)

## Phase 4: Polish

- [X] T006 Describe the new behaviour in `docs/cli/README.md`
- [X] T007 Add rows to `tests/test-audit.tsv` and, for `core.` and `cli.` tests, to `docs/lab/engineering/gates/core-step-dropped-tests.tsv`
- [X] T008 Compile `midigenesis`, `mg_core_tests`, `mg_oracle_smf` without warnings
- [X] T009 Run `core.midi_format0`, `cli.export_format0` (left to the final test run) (met: both passed in the gate on 2545c2dbc6, judged by the independent reader 2026-12-23)

## Dependencies

T001 first. Within a story the test is written before the code. The last three tasks follow in order.

## Parallel example

The documents can be written beside the code; they are other files.

## Implementation strategy

One story; it is delivered as a whole.
