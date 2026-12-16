# Tasks: DAW lane layout

**Input**: design documents in this folder. **Tests**: written and compiled, not run in this build phase.

## Phase 1: Setup

No setup task: new source files are found by the build.

## Phase 2: Foundational

- [X] T001 Declare the layout, its limits and functions in `include/midigenesis/core/daw_layout.h`

## Phase 3: User Story 1 - One layout for every song

**Independent test**: the first task of this phase.

- [X] T002 [US1] Write `tests/core_standalone/daw_layout_check.cpp` (`core.daw_layout`): both shipped layouts, one written form, every refusal with lane and field, no product name (FR-001, FR-002, FR-005, FR-006)
- [X] T003 [US1] Write `tests/cmake/lanes_layouts.cmake` (`cli.lanes.layouts`): list, show, copy, check, existing file (FR-003, FR-006, FR-007)
- [X] T004 [US1] Implement format, check and shipped layouts in `src/core/daw_layout.cpp` (FR-001, FR-002, FR-005, FR-006)
- [X] T005 [US1] Implement list, show, check and copy in `src/cli/lanes_cli.cpp` and the dispatch in `src/cli/main.cpp` (FR-003)

## Phase 4: User Story 2 - Change a layout

**Independent test**: the first task of this phase.

- [X] T006 [US2] Extend both tests: change, add, remove, refused change keeps the bytes (FR-004, FR-005)
- [X] T007 [US2] Implement set and remove in `src/cli/lanes_cli.cpp` (FR-004, FR-005, FR-007)

## Phase 5: Polish

- [X] T008 Describe it in `docs/cli/README.md` and `docs/lab/reference/production/lane-layouts.md`
- [X] T009 Add rows to `tests/test-audit.tsv` and `docs/lab/engineering/gates/core-step-dropped-tests.tsv`
- [X] T010 Compile `midigenesis`, `mg_core_tests` without warnings
- [x] T011 Run the new tests (left to the final test run) _[ran: core.daw_layout, cli.lanes.layouts Passed in gate 4 (MG-1000 run 20261215T024320Z, f9c3f0e7d) and gate 6 (MG-1000 run 20261215T072418Z, 9deed70b4) test-product.log; ticked by the ledger helper after checking both logs]_

## Dependencies

The stories follow in order. Within a story the test is written before the code.

## Parallel example

The document can be written beside the code.

## Implementation strategy

User Story 1 is useful alone and comes first.
