# Tasks: Whole exit-code table of the provider, consent and budget commands (MG-3304)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/exit-table-check.md, quickstart.md

## Phase 1: Setup

- [X] T001 Create tests/cli/studio/provider/exit_table_check.cpp with the MG-685 test host (in-memory project per name), runStudio helper and a mode dispatcher (contract | runs | census) printing `studio_provider_exit_table_check: OK <mode>`

## Phase 2: Foundational

- [X] T002 Add the contract table to tests/cli/studio/provider/exit_table_check.cpp: the research R1 codes with exits 2, 3, 4, 7, 8, 9, 10, with a comment naming specs/685-mg-685-provider-consent-and-budget-commands-offline-def/contracts/studio-provider.md as the source

## Phase 3: User Story 1 - Every documented error ends with its documented exit (P1)

- [X] T003 [US1] Mode `contract` in tests/cli/studio/provider/exit_table_check.cpp: an oracle over a mapping function reports every contract row whose exit differs; 0 defects with `exitCodeFor`; exactly 1 defect (`studio.consent.required`) with a planted wrapper returning 7 for it; print `planted caught: studio.consent.required 8 -> 7`

## Phase 4: User Story 2 - Every declared exit is reached by a real run (P1)

- [X] T004 [US2] Mode `runs` in tests/cli/studio/provider/exit_table_check.cpp: the research R3 runs (exit 9 twice: no session and exhausted) on in-memory projects with the fixtures; each run's exit equals `exitCodeFor(error.code)` (0 with no error), is in `Registry::find(name)->exitCodes` of a registry with `addProviderCommands`, is never 5 or 6; all of 0, 2, 3, 4, 7, 8, 9, 10 reached; consent only with `--i-agree`

## Phase 5: User Story 3 - No undocumented code (P2)

- [X] T005 [US3] Mode `census` in tests/cli/studio/provider/exit_table_check.cpp: read the studio_provider.cpp path argument, collect quoted literals starting `studio.consent.`, `studio.budget.`, `studio.provider.`; exact rows must exist in `studioErrorCodes()` or be covered by a family row; a literal ending in `.` or `_` must be covered by a family row; at least 5 literals found (guards an empty read)

## Phase 6: Polish

- [X] T006 Register core.studio_provider_exit_table_contract, _runs and _census in tests/cli/studio/provider/provider.cmake (mg_test_program into mg_core_tests, links mg_studio_cli mg_core, PASS_REGULAR_EXPRESSION, TIMEOUT 300) and add sorted dropped-list rows only if the core step drops them (tests/governance/gate_core_step/core-step-dropped-tests.tsv)
- [x] T007 Reconfigure, build mg_core_tests through the token, run `^core\.studio_provider_exit_table_(contract|runs|census)$` plus `^core\.r6_studio_` and record Results in plan.md

## Dependencies

T001 -> T002 -> T003; T004 and T005 after T001; T006-T007 last.

## Implementation strategy

MVP is US1 + US2 (the table and the reached exits); US3 closes undocumented codes.
