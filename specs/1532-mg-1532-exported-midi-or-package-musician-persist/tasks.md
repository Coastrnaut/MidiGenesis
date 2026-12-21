# Tasks: What a song keeps through export and import

**Input**: design documents in this folder. **Tests**: written and compiled, not run in this build phase.

## Phase 1: Setup

None.

## Phase 2: Foundational

None.

## Phase 3: User Story 1 - The song is still itself

**Independent test**: the first task of this phase.

- [x] T001 [US1] Extend `tests/core_standalone/midi_round_trip_check.cpp`, modes `roles` and `ai_mark` (FR-001, FR-004)
- [x] T002 [US1] Write the marks in `src/midi/song_marks.cpp`; read role and AI mark in `src/midi/smf.cpp` after the other change of that file is merged (FR-001, FR-004)

## Phase 4: User Story 2 - The sounds are right

**Independent test**: the first task of this phase.

- [x] T003 [US2] Extend `tests/core_standalone/export_guard_check.cpp`, modes `bank` and `solo` (FR-002, FR-003)
- [x] T004 [US2] Order bank selects in `src/export/production_midi.cpp` when a map is used (FR-002)

## Phase 5: User Story 3 - I can see what changed

**Independent test**: the first task of this phase.

- [x] T005 [US3] Write `tests/cli/studio/catalog/export_report_check.cpp` (FR-005)
- [x] T006 [US3] Extend `tests/core_standalone/export_guard_check.cpp`, mode `file_list` (FR-006)
- [x] T007 [US3] Add `--export-report` in `src/cli/studio/studio_album_export.cpp` (FR-005)
- [x] T008 [US3] Add the choice in `src/export/export_assistant.cpp` and `src/gui/export_assistant_dialog.cpp` (FR-006)

## Phase 6: Polish

- [x] T009 Describe it in `docs/cli/README.md` and `docs/lab/reference/production/round-trip.md`
- [x] T010 Add rows to `tests/test-audit.tsv` and `docs/lab/engineering/gates/core-step-dropped-tests.tsv`
- [x] T011 Compile the core tests and the command lines without warnings
- [x] T012 Run the new tests (left to the final test run) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

The stories follow in order. Within a story the test is written before the code.

## Parallel example

The documents can be written beside the code.

## Phase 7: Second pass of checklist, analysis and convergence (2026-12-13)

- [x] T013 [US1] Add a song with more parts than channels to the mode `roles` of `tests/core_standalone/midi_round_trip_check.cpp` (FR-001)
- [x] T014 Compile the changed test
