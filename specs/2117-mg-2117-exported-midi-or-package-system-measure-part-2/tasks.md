# Tasks: What a MusicXML score lost

**Input**: design documents in this folder. **Tests**: written and compiled, not run in this build phase.

## Phase 1: Setup

None.

## Phase 2: Foundational

None.

## Phase 3: User Story 1 - What did the score lose?

**Independent test**: the first task of this phase.

- [x] T001 [US1] Extend `tests/core_standalone/musicxml_import_check.cpp`, mode `losses` (FR-001, FR-002, FR-003)
- [x] T002 [US1] Add the comparison in `src/export/musicxml_import.cpp` (FR-001, FR-002)
- [x] T003 [US1] Add `score-check` in `src/cli/main.cpp` (FR-001, FR-003)

## Phase 4: Polish

- [x] T004 Describe it in `docs/cli/README.md` and `docs/lab/reference/production/round-trip.md`
- [x] T005 Add rows to `tests/test-audit.tsv` and `docs/lab/engineering/gates/core-step-dropped-tests.tsv`
- [x] T006 Compile the core tests and the command lines without warnings
- [x] T007 Run the new tests (2026-12-19: backlog.cap_0500b.ac01_musicxml_round_trip_losses and cli.score_check pass)

## Dependencies

The stories follow in order. Within a story the test is written before the code.

## Parallel example

The documents can be written beside the code.

## Phase 5: Second pass of checklist, analysis and convergence (2026-12-13)

- [x] T008 [US1] Write `tests/cmake/score_check.cmake` (`cli.score_check`): the shown and the counted losses, `--json`, no file written, a score file, refusals (FR-001, FR-002, FR-003)
- [x] T009 Add its rows to `tests/test-audit.tsv` and `docs/lab/engineering/gates/core-step-dropped-tests.tsv`
