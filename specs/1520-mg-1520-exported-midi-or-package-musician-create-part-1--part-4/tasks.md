# Tasks: midi-export creates its folder

**Input**: design documents in this folder. **Tests**: asked for by the acceptance text; written and compiled, not run in this build phase.

## Phase 1: Setup

No setup task: the folders, targets and test drivers exist.

## Phase 2: Foundational

- [X] T001 Add `createFolders` (off by default) to `ProductionOptions` in `include/midigenesis/export/production_midi.h`

## Phase 3: User Story 1 - Export into a new folder (P1)

**Independent test**: the first task of this phase.

- [X] T002 [US1] Write `tests/cmake/midi_export_creates_folders.cmake` and register `cli.midi_export.creates_folders` in `tests/generators/CMakeLists.txt`: two missing levels, equal bytes, refusal of an empty song, a file in the path (FR-001, FR-002, FR-004, FR-006, FR-007)
- [X] T003 [US1] Extend `tests/unit/test_production_midi.cpp`: a failed write removes only the folders it made; without the option the refusal stays (FR-003, FR-005)
- [X] T004 [US1] Make and remove the folders in `src/export/production_midi.cpp` (FR-001 to FR-004)
- [X] T005 [US1] Set the option in `cmdMidiExport` in `src/cli/main.cpp` (FR-001)

## Phase 4: Polish

- [X] T006 Describe the new behaviour in `docs/cli/README.md` and `docs/lab/reference/guides/song-and-album.md`
- [X] T007 Add rows to `tests/test-audit.tsv` and, for `core.` and `cli.` tests, to `docs/lab/engineering/gates/core-step-dropped-tests.tsv`
- [X] T008 Compile `midigenesis`, `mg_qt_tests` without warnings
- [X] T009 Run `cli.midi_export.creates_folders`, `test_production_midi` (left to the final test run) (met: both passed in the gate on 2545c2dbc6, judged by the independent reader 2026-12-23)

## Dependencies

T001 first. Within a story the test is written before the code. The last three tasks follow in order.

## Parallel example

The documents can be written beside the code; they are other files.

## Implementation strategy

One story; it is delivered as a whole.
