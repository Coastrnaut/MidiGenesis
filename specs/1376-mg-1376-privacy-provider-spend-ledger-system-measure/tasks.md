# Tasks: Cost per accepted song, retries, discards and fallbacks included (MG-1376)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/accepted-cost.md

**Test regex (targeted run)**: `^(backlog\.cap_0090\.ac01_measure_retrie_accepted_song_cost|cli\.cap_0090_factory_accepted_cost|core\.factory_(run|cells)|governance\.(interface_index|r6_test_honesty))$` plus the CLI suite because src/cli changes.

**Tests**: requested by the acceptance text (named test and planted failure).

## Phase 1: Setup

- [x] T001 Stage and open tasks (planned as a file RESUME.md; none is kept: this list has the open tasks, and the commit messages the stage)

## Phase 2: Foundational

- [x] T002 Create include/midigenesis/orchestration/factory_accepted_cost.h: `kAcceptedCostSchema = "mg.factory.accepted_cost/1"`, structs `AttemptCost` (basis "reported | worst_case | unknown"), `AcceptedSongRow`, `AcceptedCostReport` per data-model.md, `Result<AcceptedCostReport> acceptedCosts(const std::string& runDir, bool usePicks)` and `Json acceptedCostJson(const AcceptedCostReport&)`; contract comment naming specs/1376-*/contracts/accepted-cost.md; re-run `cmake --preset windows-msvc-ninja` (sources are globbed)

## Phase 3: User Story 1 - each accepted song counts all its attempts (P1)

**Independent test**: `backlog.cap_0090.ac01_measure_retrie_accepted_song_cost` (case `songs`)

- [x] T003 [US1] In src/orchestration/factory_accepted_cost.cpp read run.json `cells` (factory.run when missing), every `cells/NNN/attempt-K/record.json` in order (use `mg::ai::factory::attemptFolder`), price each attempt "reported cost_usd_eq only with budget.settled == true, else caps.cell_worst_usd_eq, else unknown" (the spendSoFar rule, src/ai/factory/factory_run.cpp:308-329); unreadable record → worst case or unknown, state "unreadable"; no end → state "sending"
- [x] T004 [US1] In the same file build one `AcceptedSongRow` per cell whose latest state from `mg::ai::factory::cellStates(runDir)` is "replied" (the rule `completion` uses, src/ai/factory/factory_watch.cpp:242, research 2026-12-31: a kept reply with a matching receipt counts as delivered at the worst case, any other interrupted send is uncertain and never accepted): attempts, retries = attempts - 1, song_cost = sum of all attempts, accepted_attempt_cost = the latest attempt, basis and at_least ("true when any attempt is unknown")
- [x] T005 [US1] Case `songsAndRun` in tests/core_standalone/factory_accepted_cost_check.cpp: a planted run folder (song 1: refused 0.10, failed 0.20, replied 0.30; song 3: one reply of 0.25) gives 0.60 with two retries and 0.30 for the accepted attempt alone, and 0.25 and 0.25. Two reports made up in the test that count only the accepted attempts, one per song (0.30 for song 1) and one in the total (0.55), are told apart from the right one by the same comparison (US1 scenario 3, SC-002)

## Phase 4: User Story 2 - run cost per accepted song includes discards and fallbacks (P1)

**Independent test**: same program, case `run`

- [x] T006 [US2] In src/orchestration/factory_accepted_cost.cpp add the run summary: accepted, attempts, total, discards {cells, attempts, cost} = all attempts of cells not accepted, fallbacks {attempts, cost} = attempts with `route_match == false` (absent = true), per_accepted_song = total / accepted or null ("none"); exact double sums, printed with 6 decimals only in output
- [x] T007 [US2] `usePicks`: accepted = cells of `mg::factory::readPicks(runDir)` that are delivered; an undelivered pick adds error `factory.accepted_cost_pick_undelivered`; `factory.picks_missing` / `factory.picks_schema` are refusals
- [x] T008 [US2] In the same case `songsAndRun`: with song 2 (refused 0.15, held 0.40) and song 3 on another route: 2 of 3 delivered, total 1.40 with 6 attempts, thrown away 0.55, one attempt on another route at 0.25, 0.70 per delivered song. With picks: song 1 counts once, 1.40 per picked song, and a pick without a delivered song is named. No delivered song: per accepted song null

## Phase 5: User Story 3 - unknown and mock never shown as real or zero (P2)

**Independent test**: same program, case `honesty`; CLI test `cli.cap_0090_factory_accepted_cost`

- [x] T009 [US3] In src/orchestration/factory_accepted_cost.cpp: mock run (every record `mock: true`) → every cost 0 and report.mock true; mixed mock and real → refusal `factory.accepted_cost_mixed`; unknown sets at_least on the song and the run, never adds 0 as a known value
- [x] T010 [US3] Case `unknownAndMock` in tests/core_standalone/factory_accepted_cost_check.cpp: an attempt without a settled cost, a damaged record and an attempt whose folder is gone count at the worst case ("at most"); without a worst case the cost is unknown and the total "at least"; a mock run costs 0 and says so; mock and real attempts in one folder are refused. The bytes of every file in the folder are the same after each report
- [x] T011 [US3] Row `accepted-cost` in src/cli/factory_batch_cli.cpp beside `cells` (`--run`, `--picks`, `--json`; text lines per contracts/accepted-cost.md; refusals through `refuse`, exit 2) and add "accepted-cost" to `kBatch` in `isFactoryBatchCommand`
- [x] T012 [US3] tests/cli/factory_accepted_cost.cmake: builds the planted run folder of T008 with file(WRITE), runs `midigenesis factory accepted-cost --run DIR --json`, checks the JSON values and `--picks`, checks a mixed folder exits 2 with `factory.accepted_cost_mixed`, prints `cli.cap_0090_factory_accepted_cost: OK`

## Phase 6: Polish

- [x] T013 Register program `factory_accepted_cost_check` and test `backlog.cap_0090.ac01_measure_retrie_accepted_song_cost` (PASS_REGULAR_EXPRESSION "factory_accepted_cost_check: OK", TIMEOUT 300) in tests/privacy_provider.cmake; register `cli.cap_0090_factory_accepted_cost` in tests/cli/CMakeLists.txt beside `cli.factory_post`
- [x] T014 Regenerate tests/resources/generated/reference/interfaces/interface-index.json for `factory accepted-cost` and `mg.factory.accepted_cost/1` (tests/governance/interface_index/interface_index.cmake MODE=write, then MODE=check "0 defects"); add a reviewed honesty entry for `factory_accepted_cost_check` in tests/r6/end_user_paths/honesty-reasons.json if the honesty check asks for one
- [x] T015 Build `mg_core_tests` and `midigenesis` through the build token and run the targeted regex; record results in specs/1376-mg-1376-privacy-provider-spend-ledger-system-measure/RESUME.md (instead of RESUME.md: closeout/group-1-logs/t12-named-tests.log and t11-lists-and-honesty.log, 2026-12-31: all green but governance.r6_test_honesty, which needs every test program built; open until the gate has run it: passed in gate 43, run 20270102T033636Z)

## Phase 7: Research's sentences (2026-12-31)

- [x] T016 "at most" with the number of attempts, the unit, "delivered"/"picked" songs, joined songs named, "run still going, figures so far", attempts whose folder is gone; cases `unknownAndMock` and `recoveredJoinedLive`

## Dependencies

T002 before all. US1 (T003-T005) before US2 (T006-T008, same file). US3 T009-T010 after T006; T011-T012 after T009. T013-T015 last.

## Parallel examples

T011 (CLI file) can start beside T006-T010 once T002's header exists. T014 waits for T011.

## Implementation strategy

MVP: US1 (song cost with retries), then US2 (run figures), then US3 (honesty and the CLI row).
