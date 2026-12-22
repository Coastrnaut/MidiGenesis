# Tasks: MG-2341 Semantic MGL diff

**Input**: Design documents from `specs/2341-mg-2341-mgl-semantic-diff/`
**Tests**: requested (SC-001..SC-004, cli.mg2341_mgl_diff).

## Phase 1: Setup

- [ ] T001 Confirm no `mgl diff` subcommand exists (`git grep -n '"diff"' src/cli/mgl_cli.cpp`: 0 hits) and note it in specs/2341-mg-2341-mgl-semantic-diff/research.md

## Phase 2: User Story 1 - compare two plans (P1)

**Independent Test**: cli.mg2341_mgl_diff.

- [ ] T002 [US1] Add `cmdDiff` to src/cli/mgl_cli.cpp: exactly two positionals (else usage, exit 2); planSizeOk and readInput for each (exit 3 on a read failure); `mgl::formatSource(text, OutputForm::Text)` for each, diagnostics printed and exit `cliExitCode` (4) on failure; equal texts print `same: A B` exit 0; otherwise trim common prefix/suffix, LCS on the middle (fallback "all removed then all added" above 16,000,000 cells), print `- `/`+ ` lines (removed before added at each change) and `differ: N removed, M added`, exit 5
- [ ] T003 [US1] Add the dispatch (`sub == "diff"`, no options) and the usage line `midigenesis mgl diff A B` with one explanatory line in src/cli/mgl_cli.cpp
- [ ] T004 [P] [US1] Write tests/cli/mgl/mg2341_mgl_diff.cmake: a base plan; three formatting-only variants (extra spaces, a comment, CRLF line endings) each `same:` exit 0; a changed variant (tempo changed, one section added) with the exact expected `-`/`+` lines from the two canonical forms and the `differ:` counts, exit 5; an unparsable plan exit 4; a missing file exit 3; one argument exit 2; same file twice `same`; deterministic (two runs, same bytes)
- [ ] T005 [US1] Register cli.mg2341_mgl_diff in tests/cli/CMakeLists.txt (PASS_REGULAR_EXPRESSION "mg2341_mgl_diff: OK") and add its row to tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 3: Polish

- [ ] T006 [P] Add the command line and one sentence to docs/mgl/README.md
- [ ] T007 Regenerate the interface index (MODE=write, then MODE=check 0 defects) if it lists mgl subcommands
- [ ] T008 Planted fault: compare the raw bytes instead of the canonical forms; record that the test fails in specs/2341-mg-2341-mgl-semantic-diff/evidence/planted-fault.md
- [ ] T009 Build midigenesis and run `ctest -R "^cli\.(mg2341_mgl_diff|r6_mgl_grammar)$|^governance\.(interface_index|r6_test_honesty)$"`; record in evidence/tests.md

## Dependencies

T001 → T002 → T003 → T005 → T008 → T009; T004 and T006 beside T002.

## Implementation strategy

One story; MVP is the whole feature.
