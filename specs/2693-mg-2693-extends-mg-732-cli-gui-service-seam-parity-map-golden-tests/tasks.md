# Tasks: MG-2693 independent census and planted parity proof

**Input**: specs/2693-mg-2693-extends-mg-732-cli-gui-service-seam-parity-map-golden-tests/
**Tests**: requested by the ledger acceptance (backlog.r8_420.ac01..ac03).

## Phase 1: Setup

- [x] T001 Create tests/cli/studio/parity/parity_census.cpp (program mg2693_parity_census_check, modes `ac01 <root>` and `ac02 <root>`, Qt-free, links mg_studio_cli and mg_core) and register it with backlog.r8_420.ac01 and .ac02 in tests/cli/studio/parity/parity.cmake (PASS_REGULAR_EXPRESSION "mg2693_parity_census_check acNN: OK", TIMEOUT 300)

## Phase 2: User Story 1 - legacy, experiment and reference completeness (P1)

- [x] T002 [US1] Mode ac01: live command set from `st::builtinRegistry().rows()`; reference set from `### studio <name>` headings after `## Commands` in tests/resources/generated/reference/cli/cli-reference.md; catalog set from `## studio <name>` headings in command-catalog.md; audit summary `violations` 0 and `unmapped` 0; every `legacy`, `mcp` and `experiments` row with coverage `studio` names (`value`) a live command; print `CENSUS <kind> <source> <count>` and `CENSUS missing <id> in <source>`
- [x] T003 [US1] ac01 plants (FR-008): reference text with one command heading removed, and audit with one studio row renamed to "no such command"; each must be reported (`CENSUS planted <name> caught`)

## Phase 3: User Story 2 - joined independent count (P1)

- [x] T004 [US2] Mode ac02: IA action and dialog sets from `mg::shell::embeddedIaCatalogue()`, the IA catalogue file (same path as the parity check), parity-map.json `ia` keys and studio-action-audit.json `ia` rows (kind action or dialog); all equal; live commands equal the map's `commands` keys; each of governance.r6_cli_parity, cli.r6_parity_execute, cli.r6_parity_golden, cli.r6_studio_repeat_identity appears once as `add_test(NAME <name>` in parity.cmake; dry-run cases from `dry.push_back({"<cmd>"` in parity_check.cpp are seam commands; print `CENSUS dry_run` and `CENSUS no_dry_run` lines
- [x] T005 [US2] ac02 plants (FR-008): map copy without one IA id; registration text with one name added twice; each caught

## Phase 4: User Story 3 - planted per-command parity (P2)

- [x] T006 [US3] In tests/cli/studio/parity/parity_check.cpp add `g_plantSeedOffset` (0 default) added to the plan-apply direct compile seed, collect DIFFERENT commands in `g_different`, and mode `golden-planted <root> <scratch> <transcript>`: offset 1, run modeGolden, require `g_different == {"plan apply"}`, reset failures, then run modePlanted into `<scratch>/map`; print `r6_cli_parity_check: OK golden-planted different=plan apply planted=map` (the planted run prints its own count `OK planted <n>` above)
- [x] T007 [US3] Register backlog.r8_420.ac03 in parity.cmake (TIMEOUT 600, PASS_REGULAR_EXPRESSION "r6_cli_parity_check: OK golden-planted")

## Phase 5: Polish

- [x] T008 Re-run `cmake --preset windows-msvc-ninja`, build mg_core_tests through the build token, run `ctest -R "^(backlog\.r8_420\.|governance\.r6_cli_parity|cli\.r6_parity_golden|governance\.(interface_index|r6_test_honesty|gate_core_step_dropped_list)$)"` through the test token
- [x] T009 Add rows for backlog.r8_420.ac01..ac03 to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops them (sorted)
- [x] T010 Confirm no committed file changed (git status shows only the new and edited sources)

## Dependencies

T001 -> T002 -> T003; T001 -> T004 -> T005; T006 -> T007; T008 after all; T009, T010 after T008.

## Parallel opportunities

T002/T004 (one file, sequential); T006 is a different file and can be written beside them.

## Implementation strategy

MVP: US2 (the joined count); then US1 and US3.
