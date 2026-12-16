# Tasks: No studio option is dropped

**Input**: design documents in this folder. **Tests**: written and compiled, not run in this build phase.

## Phase 1: Setup

- [x] T001 Compare the options in catalog examples, tests, guides and `scripts/experiments` with the parameter lists (FR-005)

## Phase 2: Foundational

None.

## Phase 3: User Story 1 - What I type has an effect

**Independent test**: the first task of this phase.

- [x] T002 [US1] Write `tests/cli/studio/catalog/options_check.cpp` (`core.r6_studio_options`): every parameter of every command is taken as an option, types, repeated values, aliases (FR-001)
- [x] T003 [US1] Add `takeOptions` in `src/cli/studio/studio_catalog.cpp` and yes/no parameters in the parser of `src/cli/studio/studio_core.cpp` (FR-001)

## Phase 4: User Story 2 - A wrong option is refused

**Independent test**: the first task of this phase.

- [x] T004 [US2] Extend the test: unknown option, nearest name, request with other options, nothing written (FR-002, FR-003, FR-004)
- [x] T005 [US2] Refuse them in `takeOptions` (FR-002, FR-003, FR-004)

## Phase 5: Polish

- [x] T006 Describe it in `docs/cli/README.md`
- [x] T007 Add rows to `tests/test-audit.tsv`
- [x] T008 Compile `midigenesis_studio_core`, `midigenesis_ws`, `mg_core_tests` without warnings
- [x] T009 Run the new test (left to the final test run) _[ran: core.r6_studio_options Passed in gate 4 (MG-1000 run 20261215T024320Z, f9c3f0e7d) and gate 6 (MG-1000 run 20261215T072418Z, 9deed70b4) test-product.log; ticked by the ledger helper after checking both logs]_

## Dependencies

The stories follow in order. Within a story the test is written before the code.

## Parallel example

The document can be written beside the code.

## Implementation strategy

User Story 1 and 2 belong in one change: an option is either passed on or refused.

## Phase 6: Second reading

- [x] T010 Show only the name of an option given as --name=VALUE in src/cli/option_table.h, src/cli/judge_cli.cpp, src/cli/mgl_cli.cpp and src/cli/studio (FR-007)
- [x] T011 Refuse an option and --params with different values in src/cli/studio/studio_catalog.cpp (FR-006)
- [x] T012 Cases in tests/cli/studio/catalog/options_check.cpp and tests/scripts/cli_option_check.cpp (written, not run)
- [x] T013 Compile
- [x] T014 Run core.r6_studio_options and the option tests of the two other programs _[ran: core.r6_studio_options, cli.option_needs_value, cli.unknown_option, workspace.cli_option_needs_value, workspace.cli_option_unknown Passed in gate 4 (MG-1000 run 20261215T024320Z, f9c3f0e7d) and gate 6 (MG-1000 run 20261215T072418Z, 9deed70b4) test-product.log; ticked by the ledger helper after checking both logs]_

## Phase 7: Second pass of checklist, analysis and convergence (2026-12-13)

- [x] T015 [US1] Add a case to `tests/cli/studio/catalog/options_check.cpp` that the report of `bench run` shows the iterations and the warm-up that were asked for (FR-001, User Story 1, scenario 2)
- [x] T016 Compile the changed test
