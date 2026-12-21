# Tasks: Open a MusicXML score as a song

**Input**: design documents in this folder. **Tests**: written and compiled, not run in this build phase.

## Phase 1: Setup

None.

## Phase 2: Foundational

None.

## Phase 3: User Story 1 - My score becomes a song

**Independent test**: the first task of this phase.

- [x] T001 [US1] Extend `tests/core_standalone/musicxml_import_check.cpp`, modes `round_trip` and `foreign` (FR-001, FR-002, FR-003)
- [x] T002 [US1] Add `include/midigenesis/export/musicxml_import.h` and `src/export/musicxml_import.cpp` (FR-001, FR-002, FR-003)
- [x] T003 [US1] Accept the endings in `src/cli/main.cpp` (FR-005)

## Phase 4: User Story 2 - A bad file does no harm

**Independent test**: the first task of this phase.

- [x] T004 [US2] Extend `tests/core_standalone/musicxml_import_check.cpp`, mode `bad_files` (FR-004)
- [x] T005 [US2] Refuse them in `src/export/musicxml_import.cpp` (FR-004)

## Phase 5: Polish

- [x] T006 Describe it in `docs/cli/README.md` and `docs/lab/reference/production/round-trip.md`
- [x] T007 Add rows to `tests/test-audit.tsv` and `docs/lab/engineering/gates/core-step-dropped-tests.tsv`
- [x] T008 Compile the core tests and the command lines without warnings
- [x] T009 Run the new tests (left to the final test run) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

The stories follow in order. Within a story the test is written before the code.

## Parallel example

The documents can be written beside the code.

## Phase 6: Second pass of checklist, analysis and convergence (2026-12-13)

- [x] T010 [US1] Read a score with `lanes export`, `lanes album` and `adherence` too, through one function in `src/export/musicxml_import.cpp` (FR-005)
- [x] T011 [US1] Add a score as the song to `tests/cmake/lanes_export.cmake` (FR-005)
- [x] T012 [US2] Name a score in UTF-16 as that, in `src/export/musicxml_import.cpp` and the mode `bad_files` (FR-004)
- [x] T013 Compile the changed files
- [x] T014 Try `lanes export` with a score by hand
