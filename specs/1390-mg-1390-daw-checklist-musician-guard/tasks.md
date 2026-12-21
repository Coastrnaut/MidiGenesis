# Tasks: Leave muted tracks out of the exported song file

**Input**: design documents in this folder. **Tests**: asked for by the acceptance text; written and compiled, not run in this
build phase.

## Phase 1: Setup

- [X] T001 Register `cli.midi_export.exclude_muted_song_file` in `tests/generators/CMakeLists.txt` beside the other `cli.midi_export` tests

## Phase 2: Foundational

- [X] T002 Add `songFileSmf` (the SMF that is written as the song file) and the matching report filter to `include/midigenesis/export/production_midi.h`

## Phase 3: User Story 1 - Take only the sounding tracks to the DAW (P1)

**Goal**: one export agrees with itself. **Independent test**: `cli.midi_export.exclude_muted_song_file`.

- [X] T003 [US1] Write `tests/cmake/midi_export_exclude_muted.cmake`: export a fixture project with a muted track with and without the option; check song file, stems, `stems.json`, checklist, project file unchanged, and the refusal when all tracks with music are muted
- [X] T004 [US1] Change the expected song track count with the option in `tests/unit/test_production_midi.cpp` and add the cases muted and empty, all muted, and equal end tick
- [X] T005 [US1] Implement the filter, the reason rule (`muted` when the option is on and the track is muted, also when it is empty), the refusal `production.empty` and the report filter in `src/export/production_midi.cpp` (FR-001..FR-006)
- [X] T006 [US1] Print the line about excluded tracks and leave out lane boxes of excluded tracks in `dawImportChecklist` in `src/export/production_midi.cpp` (FR-002, FR-007)
- [X] T007 [US1] Teach `tests/oracles/fileformat/production.cpp` the place of a kept track in a filtered song file and the reason rule, keeping exports of earlier versions readable

## Phase 4: User Story 2 - A guide that matches the export (P2)

**Goal**: no stale limitation. **Independent test**: read the list of known limitations.

- [X] T008 [P] [US2] Remove the limitation from `docs/lab/reference/production/daw-import-checklist.md`
- [X] T009 [P] [US2] Describe the option in `docs/lab/reference/production/midi-production-export.md` and `docs/cli/README.md`

## Phase 5: Polish

- [X] T010 Add rows to `tests/test-audit.tsv` and `docs/lab/engineering/gates/core-step-dropped-tests.tsv`
- [X] T011 Compile `midigenesis`, `mg_oracle_smf` and `mg_qt_tests` without warnings
- [x] T012 Run `cli.midi_export.exclude_muted_song_file`, `test_production_midi`, `core.production_midi` and `oracle.production_midi` (left to the final test run) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

T002 before T005; T003 and T004 before T005; T005 before T006 and T007; T008 and T009 any time; T010 after T001; T011 after all code;
T012 last.

## Parallel example

T008 and T009 touch other files than T005 to T007.

## Implementation strategy

User Story 1 alone is useful; User Story 2 follows in the same change because the guide would otherwise be wrong.
