# Tasks: A safe export: muted tracks, notation, changed target

**Input**: design documents in this folder. **Tests**: written and compiled, not run in this build phase.

## Phase 1: Setup

None.

## Phase 2: Foundational

None.

## Phase 3: User Story 1 - Muted tracks stay out

**Independent test**: the first task of this phase.

- [x] T001 [US1] Write `tests/core_standalone/export_guard_check.cpp`, mode `exclude_muted` (FR-001, FR-002, FR-003, FR-006)
- [x] T002 [US1] Add the option to `src/export/package.cpp`, `src/cli/main.cpp` and `src/cli/studio/studio_album_export.cpp` (FR-001, FR-002, FR-003)

## Phase 4: User Story 2 - The score is checked

**Independent test**: the first task of this phase.

- [x] T003 [US2] Write `tests/core_standalone/musicxml_import_check.cpp`, mode `lint` (FR-004)
- [x] T004 [US2] List the findings in `src/export/package.cpp` and print them in `src/cli/main.cpp` (FR-004)

## Phase 5: User Story 3 - Nothing new is overwritten

**Independent test**: the first task of this phase.

- [x] T005 [US3] Extend `tests/core_standalone/export_guard_check.cpp`, mode `target` (FR-005)
- [x] T006 [US3] Compare the lists in `src/export/export_assistant.cpp` and `src/gui/export_assistant_dialog.cpp` (FR-005)

## Phase 6: Polish

- [x] T007 Describe it in `docs/cli/README.md` and `docs/lab/reference/production/round-trip.md`
- [x] T008 Add rows to `tests/test-audit.tsv` and `docs/lab/engineering/gates/core-step-dropped-tests.tsv`
- [x] T009 Compile the core tests and the command lines without warnings
- [x] T010 Run the new tests (left to the final test run) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

The stories follow in order. Within a story the test is written before the code.

## Parallel example

The documents can be written beside the code.

## Phase 7: Second pass of checklist, analysis and convergence (2026-12-13)

- [x] T011 [US1] Refuse an export of muted tracks only before the destination folder is made, in `src/cli/main.cpp` (FR-003)
- [x] T012 [US1] Add the case to `tests/cmake/midi_export_exclude_muted.cmake` (FR-003)
- [x] T013 [US2] Say in `src/mcp/tools/export_tools.cpp` how many findings were left out (FR-004)
- [x] T014 Compile the changed files
