# Tasks: Studio CLI for autonomous runs (MG-767)

**Input**: specs/767-mg-767-studio-cli-for-autonomous-runs/ (spec.md, plan.md, contracts/auto-cli.md, data-model.md)

**Pipelined rule**: implement starts only once MG-763 is done (this group) and merged state is current (`git merge main`).

## Phase 1: Setup

- [x] T001 Bind the feature (`mg_ledger bind MG-767`) and create specs/767-mg-767-studio-cli-for-autonomous-runs/
- [ ] T002 Confirm MG-763 implemented on this branch (or on main) and merge main

## Phase 2: Foundational

- [ ] T003 Add src/cli/studio_auto.cpp to src/cli/studio_sources.cmake with empty registrations of the six commands; re-run `cmake --preset windows-msvc-ninja`
- [ ] T004 Add the group error codes to the studio error-code table in src/cli/studio_core.cpp: `orch.auto.provider_refused` 7, `orch.auto.budget_cap` 9, `orch.auto.run_unknown` 5, `orch.auto.internal` (class of the failing step), `orch.auto.limit` 7
- [ ] T005 Register CTests `cli.r6_auto_run`, `cli.r6_auto_exit_codes`, `cli.r6_auto_batch`, `cli.r6_auto_no_promote` (tests/r6/autonomy/cli/auto_cli.cmake via -DMODE=..., midigenesis_ws; print `skip: ...` plus the OK line when absent) and `governance.r6_auto_dependency_direction` (mg_core_tests program) in tests/r6/autonomy/cli/ and the including CMakeLists; honesty-reasons.json entry if a new pass-pattern program key appears

## Phase 3: User Story 1 - run headless (P1)

**Independent test**: `ctest --preset windows-msvc-release -R "^cli\.r6_auto_run$"`

- [ ] T006 [US1] Write the run part of tests/r6/autonomy/cli/auto_cli.cmake (MODE run): create a workspace, run every arm offline and the mock script, validate each envelope (schema, result fields of the contract, `result.arm`, provider label, cost 0, main head unchanged)
- [ ] T007 [US1] Implement `auto run` in src/cli/studio_auto.cpp: flag validation (plan xor mock_script; arm; n 1..64; seed), JSON parsing (exit 4), provider check, budget cap check ("requests 0..10,000, seconds 1..604,800, cost_micros = 0, evaluations >= 1"), session open on draft branch `auto/run-<n>`, person start with the budget as limits, loop wiring (RuleStopPolicy, DecisionLog, TaxonomyLocator, ArchiveSelector or GreedySelector, Resample arm), `run_end` record, envelope
- [ ] T008 [US1] Implement the `single` and `best-of-n` arms in src/cli/studio_auto.cpp from the public loop pieces (seeds seed..seed+N-1, best by betterLexicographic, one decision record each)

## Phase 4: User Story 2 - inspect and stop (P1)

**Independent test**: `ctest --preset windows-msvc-release -R "^cli\.r6_auto_run$"` (inspection part)

- [ ] T009 [US2] Extend auto_cli.cmake (MODE run): after a run, `status`, `log` (chain intact), `curve` (monotone, last point = final revision), `faults` (sum check); `stop` then a new run refused with exit 7 `orch.auto.limit`; unknown run exit 5
- [ ] T010 [US2] Implement `status`, `log`, `curve`, `faults`, `stop` in src/cli/studio_auto.cpp over the MG-762 log of the run's session

## Phase 5: User Story 3 - exit codes, batch, no promotion, dependency direction (P1)

**Independent test**: `ctest --preset windows-msvc-release -R "^(cli\.r6_auto_exit_codes|cli\.r6_auto_batch|cli\.r6_auto_no_promote|governance\.r6_auto_dependency_direction)$"`

- [ ] T011 [P] [US3] Write MODE exit_codes in auto_cli.cmake: one case per error code and outcome of the contract (provider claude exit 7; cost 1 exit 9; malformed budget exit 4; unknown arm exit 2; plan and mock both exit 2; unknown run exit 5; core host exit 7); compare with the contract table
- [ ] T012 [P] [US3] Write MODE batch with tests/r6/autonomy/cli/batch-10.jsonl (10 `auto run` requests for `studio run --script`), run twice on fresh copies, compare output bytes; run under `mg_repo_check offline-probe` and require 0 outbound connections
- [ ] T013 [P] [US3] Write MODE no_promote: every command and flag combination of the contract on the scripted workspace; main head unchanged, no promote record
- [ ] T014 [P] [US3] Write tests/r6/autonomy/cli/dependency_direction_check.cpp: scan every file under the mg_core module folders for includes of src/cli or studio headers; 0 hits; a planted include in a temp copy is detected
- [ ] T015 [US3] Make outputs deterministic (session clock and ids from the seed; no wall-clock text) in src/cli/studio_auto.cpp

## Phase 6: Polish

- [ ] T016 Write docs/lab/engineering/rounds/round6/contracts/auto-cli.md and add the new error codes to docs/cli/README.md
- [ ] T017 Regenerate the command catalog (`mg_core_tests r6_studio_catalog_check docs docs/lab/reference/cli/command-catalog.md --write`) and the action audit (tests/cli/studio/audit/studio_action_audit.cmake -DMODE=write)
- [ ] T018 Pins-manifest class for batch-10.jsonl (`cmake -DCLASS=pins -P cmake/goldens_update.cmake`); run SC-006 line and record in plan.md Known issues

## Dependencies

T002 -> T003 -> T004 -> T005 -> US1 (T006 -> T007 -> T008) -> US2 (T009 -> T010) -> US3 (T011..T014 parallel, T015) -> T016 -> T017 -> T018.

## Parallel opportunities

T011, T012, T013, T014 touch different modes or files.

## Implementation strategy

MVP is US1 (`auto run` for E29); US2 adds the audit trail; US3 locks the exit and determinism contract.
