# Tasks: Lane note maps

**Input**: design documents in this folder. **Tests**: written and compiled, not run in this build phase.

## Phase 1: Setup

No setup task: new source files are found by the build.

## Phase 2: Foundational

None: it builds on the lane export.

## Phase 3: User Story 1 - Notes that fit the instrument

**Independent test**: the first task of this phase.

- [X] T001 [US1] Write `tests/core_standalone/lane_note_maps_check.cpp` (`core.lane_note_maps`): map, joined keys, range counted and written, song unchanged, same bytes without settings (FR-001, FR-002, FR-004, FR-005, FR-006)
- [X] T002 [US1] Apply map and range in `src/export/lane_export.cpp` (FR-001, FR-002, FR-004)

## Phase 4: User Story 2 - Key switches

**Independent test**: the first task of this phase.

- [X] T003 [US2] Extend the test: switch by word and by articulation, at changes only, at the song's start (FR-003, FR-004)
- [X] T004 [US2] Write the key switches in `src/export/lane_export.cpp` (FR-003, FR-004)

## Phase 5: Polish

- [X] T005 Describe it in `docs/cli/README.md` and `docs/lab/reference/production/lane-layouts.md`
- [X] T006 Add rows to `tests/test-audit.tsv` and `docs/lab/engineering/gates/core-step-dropped-tests.tsv`
- [X] T007 Compile `midigenesis`, `mg_core_tests` without warnings
- [x] T008 Run the new tests (left to the final test run) _[ran: core.lane_note_maps Passed in gate 4 (MG-1000 run 20261215T024320Z, f9c3f0e7d) and gate 6 (MG-1000 run 20261215T072418Z, 9deed70b4) test-product.log; ticked by the ledger helper after checking both logs]_

## Dependencies

The stories follow in order. Within a story the test is written before the code. It needs MG-3540.

## Parallel example

The document can be written beside the code.

## Implementation strategy

User Story 1 is useful alone and comes first.
