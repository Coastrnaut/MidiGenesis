# Tasks: Cost per accepted song, retries, discards and fallbacks included (MG-1376)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/accepted-cost.md

**Test regex (targeted run)**: `^(backlog\.cap_0090\.ac01_measure_retrie_accepted_song_cost|cli\.cap_0090_factory_accepted_cost|core\.factory_(run|cells)|governance\.(interface_index|r6_test_honesty))$` plus the CLI suite because src/cli changes.

**Tests**: requested by the acceptance text (named test and planted failure).

## Phase 1: Setup

- [ ] T001 Stage and open tasks (planned as a file RESUME.md; none is kept: this list has the open tasks, and the commit messages the stage)

## Phase 2: Foundational

- [ ] T002 Create include/midigenesis/orchestration/factory_accepted_cost.h: `kAcceptedCostSchema = "mg.factory.accepted_cost/1"`, structs `AttemptCost` (basis "reported | worst_case | unknown"), `AcceptedSongRow`, `AcceptedCostReport` per data-model.md, `Result<AcceptedCostReport> acceptedCosts(const std::string& runDir, bool usePicks)` and `Json acceptedCostJson(const AcceptedCostReport&)`; contract comment naming specs/1376-*/contracts/accepted-cost.md; re-run `cmake --preset windows-msvc-ninja` (sources are globbed)

## Phase 3: User Story 1 - each accepted song counts all its attempts (P1)

**Independent test**: `backlog.cap_0090.ac01_measure_retrie_accepted_song_cost` (case `songs`)

- [ ] T003 [US1] In src/orchestration/factory_accepted_cost.cpp read run.json `cells` (factory.run when missing), every `cells/NNN/attempt-K/record.json` in order (use `mg::ai::factory::attemptFolder`), price each attempt "reported cost_usd_eq only with budget.settled == true, else caps.cell_worst_usd_eq, else unknown" (the spendSoFar rule, src/ai/factory/factory_run.cpp:308-329); unreadable record → worst case or unknown, state "unreadable"; no end → state "sending"
- [ ] T004 [US1] In the same file build one `AcceptedSongRow` per cell whose latest state from `mg::ai::factory::cellStates(runDir)` is "replied" (the rule `completion` uses, src/ai/factory/factory_watch.cpp:242, research 2026-12-31: a kept reply with a matching receipt counts as delivered at the worst case, any other interrupted send is uncertain and never accepted): attempts, retries = attempts - 1, song_cost = sum of all attempts, accepted_attempt_cost = the latest attempt, basis and at_least ("true when any attempt is unknown")
- [ ] T005 [US1] Case `songs` in tests/core_standalone/factory_accepted_cost_check.cpp: planted run folder in a temp dir (cell 1: refused 0.10, failed 0.20, replied 0.30, all settled; cell with one reply 0.25) gives 0.600000 / 0.300000 / 2 retries and 0.250000 / 0.250000; planted report counting only the accepted attempt must differ (0.30 against 0.60) and be caught

## Phase 4: User Story 2 - run cost per accepted song includes discards and fallbacks (P1)

**Independent test**: same program, case `run`

- [ ] T006 [US2] In src/orchestration/factory_accepted_cost.cpp add the run summary: accepted, attempts, total, discards {cells, attempts, cost} = all attempts of cells not accepted, fallbacks {attempts, cost} = attempts with `route_match == false` (absent = true), per_accepted_song = total / accepted or null ("none"); exact double sums, printed with 6 decimals only in output
- [ ] T007 [US2] `usePicks`: accepted = cells of `mg::factory::readPicks(runDir)` that are delivered; an undelivered pick adds error `factory.accepted_cost_pick_undelivered`; `factory.picks_missing` / `factory.picks_schema` are refusals
- [ ] T008 [US2] Case `run` in tests/core_standalone/factory_accepted_cost_check.cpp: add cell 2 (refused 0.15, held reply 0.40) and cell 3 (replied 0.25, route_match false): accepted 2, total 1.400000, discards 0.550000, fallbacks 1 at 0.250000, per accepted song 0.700000; with picks naming cell 1: accepted 1, per accepted song 1.400000; no delivered cell: per accepted song null

## Phase 5: User Story 3 - unknown and mock never shown as real or zero (P2)

**Independent test**: same program, case `honesty`; CLI test `cli.cap_0090_factory_accepted_cost`

- [ ] T009 [US3] In src/orchestration/factory_accepted_cost.cpp: mock run (every record `mock: true`) → every cost 0 and report.mock true; mixed mock and real → refusal `factory.accepted_cost_mixed`; unknown sets at_least on the song and the run, never adds 0 as a known value
- [ ] T010 [US3] Case `honesty` in tests/core_standalone/factory_accepted_cost_check.cpp: unsettled attempt with cell worst 1.00 counts 1.000000 "worst_case"; without caps "unknown" and totals at_least; mock run 0 and mock; mixed refused; sha256 of every file in the run folder unchanged after each call
- [ ] T011 [US3] Row `accepted-cost` in src/cli/factory_batch_cli.cpp beside `cells` (`--run`, `--picks`, `--json`; text lines per contracts/accepted-cost.md; refusals through `refuse`, exit 2) and add "accepted-cost" to `kBatch` in `isFactoryBatchCommand`
- [ ] T012 [US3] tests/cli/factory_accepted_cost.cmake: builds the planted run folder of T008 with file(WRITE), runs `midigenesis factory accepted-cost --run DIR --json`, checks the JSON values and `--picks`, checks a mixed folder exits 2 with `factory.accepted_cost_mixed`, prints `cli.cap_0090_factory_accepted_cost: OK`

## Phase 6: Polish

- [ ] T013 Register program `factory_accepted_cost_check` and test `backlog.cap_0090.ac01_measure_retrie_accepted_song_cost` (PASS_REGULAR_EXPRESSION "factory_accepted_cost_check: OK", TIMEOUT 300) in tests/privacy_provider.cmake; register `cli.cap_0090_factory_accepted_cost` in tests/cli/CMakeLists.txt beside `cli.factory_post`
- [ ] T014 Regenerate tests/resources/generated/reference/interfaces/interface-index.json for `factory accepted-cost` and `mg.factory.accepted_cost/1` (tests/governance/interface_index/interface_index.cmake MODE=write, then MODE=check "0 defects"); add a reviewed honesty entry for `factory_accepted_cost_check` in tests/r6/end_user_paths/honesty-reasons.json if the honesty check asks for one
- [ ] T015 Build `mg_core_tests` and `midigenesis` through the build token and run the targeted regex; record results in specs/1376-mg-1376-privacy-provider-spend-ledger-system-measure/RESUME.md (instead of RESUME.md: closeout/group-1-logs/t12-named-tests.log and t11-lists-and-honesty.log, 2026-12-31: all green but governance.r6_test_honesty, which needs every test program built; open until the gate has run it)

## Phase 7: Research's sentences (2026-12-31)

- [ ] T016 "at most" with the number of attempts, the unit, "delivered"/"picked" songs, joined songs named, "run still going, figures so far", attempts whose folder is gone; cases `unknownAndMock` and `recoveredJoinedLive`

## Dependencies

T002 before all. US1 (T003-T005) before US2 (T006-T008, same file). US3 T009-T010 after T006; T011-T012 after T009. T013-T015 last.

## Parallel examples

T011 (CLI file) can start beside T006-T010 once T002's header exists. T014 waits for T011.

## Implementation strategy

MVP: US1 (song cost with retries), then US2 (run figures), then US3 (honesty and the CLI row).
