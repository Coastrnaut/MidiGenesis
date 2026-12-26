# Tasks: MG-2715 Fixed-point stop, revision cap and fresh samples (extends MG-761)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/stop-rules-additions.md

**Feature test regex**: `^(backlog\.r8_442\.ac0[1-3]|core\.r6_auto_stop_rules|core\.r6_auto_anytime_curve)$`

**Planted faults** (research.md R6), each a case in `auto_fixed_point_check`:
- R-a fixed_point never fires (MG-761 behaviour) -> ac01 fails.
- R-b revision_cap ignored -> ac02 fails (four repair rounds).
- R-c last fresh sample kept instead of best -> ac02 fails.
- R-d fresh phase skipped, budget left unspent -> ac02 fails.
- R-e outcome `budget_evaluations` alone after a fixed_point stop with a fresh phase -> ac03 fails.
- R-f an existing MG-761 script's steps change at defaults -> ac03's default-replay case fails.

Offline engines and mock providers only; 0 USD.

## Phase 1: Foundational

- [X] T001 (2026-12-24, build-4.log at 5ae0ef074e, test-all-1.log) Add to `StopRules` in include/midigenesis/orchestration/autonomy_stop.h: `bool fixedPoint = false;`, `std::optional<int> revisionCap;` (1..64, <= maxIterations), `bool freshSamples = false;` (requires evaluationBudget); add `fixed_point` and `revision_cap` to `kStopRuleNames` in the order of contracts/stop-rules-additions.md
- [X] T002 (2026-12-24, backlog.r8_442.ac01 Passed, group-logs/g4/test-partA-2.log) Extend `validateStopRules` in src/orchestration/autonomy/autonomy_stop.cpp: cap outside 1..64 or above maxIterations, and fresh samples without an evaluation budget, are refused (orch.auto.loop.options at the loop)
- [X] T003 (2026-12-24, ac01..ac03 Passed, test-partA-2.log) Add `bool repeatedRevision = false;` to `LoopProgress` and `phase`/`seed` to `AnytimeRecord` (JSON written only when an option is on), `freshOutcome` to `LoopRun` in include/midigenesis/orchestration/autonomy_loop.h

## Phase 2: User Story 1 - Fixed point (P1)

- [X] T004 [US1] (2026-12-24, ac01 Passed, test-partA-2.log) In `AutonomyLoop::run` (src/orchestration/autonomy/autonomy_loop.cpp) keep the set of evaluated revisions; set `LoopProgress::repeatedRevision` when a repair candidate's revision is in it
- [X] T005 [US1] (2026-12-24, ac01 Passed, test-partA-2.log) In `RuleStopPolicy::stop` (src/orchestration/autonomy/autonomy_stop.cpp:42) return `fixed_point` after `budget_evaluations` when `fixedPoint && p.repeatedRevision`
- [ ] T006 [US1] (open 2026-12-24: no product code reads a mock script's stop object; the rules come from `studio auto run --stop`, src/cli/studio/studio_auto.cpp:215-239, which the tests use) Parse `fixed_point`, `revision_cap`, `fresh_samples` from the mock-script stop object (autonomy_loop.cpp:924); absent keys keep defaults

## Phase 3: User Story 2 - Cap, fresh samples, best kept (P1)

- [X] T007 [US2] (2026-12-24, ac02 Passed, test-partA-2.log) Return `revision_cap` before `patience` when `revisionCap` is set and `p.iteration - 1 >= *revisionCap` in src/orchestration/autonomy/autonomy_stop.cpp
- [X] T008 [US2] (2026-12-24, ac02 Passed, test-partA-2.log) Fresh phase in src/orchestration/autonomy/autonomy_loop.cpp: after a repair stop of fixed_point, revision_cap or patience with `freshSamples` and budget left, realise offline songs with seed = run seed + k, evaluate, append anytime records (phase fresh, seed), count each as one evaluation (FR-011), end with `budget_evaluations` or `satisfied`; never call the provider
- [X] T009 [US2] (2026-12-24, ac02 Passed, test-partA-2.log) Keep the best over all evaluated songs (MG-761 objective, ties earliest); stage it with a `select` step when it is not the draft head; set `outcome` to `<repair>+<fresh end>` and `freshOutcome`

## Phase 4: User Story 3 and tests

- [ ] T010 [P] [US3] (open 2026-12-24: no script files were added; auto_fixed_point_check.cpp:83-100 scripts these runs in memory) Add mock scripts under tests/r6/autonomy/stop/scripts/: `fixed_point.json` (second repair returns the first repair's song), `worse_round3.json`, `fresh_better.json` (budget 7, a better fresh sample)
- [X] T011 [US3] (2026-12-24, ac01..ac03 Passed, test-partA-2.log) Write tests/r6/autonomy/stop/auto_fixed_point_check.cpp with modes `ac01` (fixed point stop at the scripted iteration, 0 further repair evaluations, R-a), `ac02` (cap 3, best kept, budget 7 fully used, R-b..R-d), `ac03` (outcome, iteration count and last anytime record agree for fixed_point, revision_cap and a fresh end; the MG-761 scripts at defaults give unchanged steps, R-e, R-f); prints `auto_fixed_point_check <mode>: OK`
- [X] T012 (2026-12-24, tests #344-#346 registered with label tier_gate and Passed, test-partA-2.log) Register in tests/core/CMakeLists.txt beside core.r6_auto_stop_rules (line 1062): `mg_test_program(mg_core_tests auto_fixed_point_check ${PROJECT_SOURCE_DIR}/tests/r6/autonomy/stop/auto_fixed_point_check.cpp)` and `backlog.r8_442.ac01|ac02|ac03` with `PASS_REGULAR_EXPRESSION "auto_fixed_point_check acNN: OK"`, TIMEOUT 600
- [X] T013 (2026-12-24: contracts/stop-rules-additions.md holds the order; `git diff origin/integ/rolling HEAD -- specs/761*` is empty) Add the two rules to the MG-761 contract's per-rule prediction table only by reference (specs/761 is gated: write the addition in this feature's contracts/stop-rules-additions.md, never edit specs/761)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T011 -> T012; T010 in parallel with T004-T009; T013 any time.

## Implementation Strategy

MVP = US1 (T001-T006 + ac01). Split if long: MG-2715a (T001-T007, ac01, cap part of ac02), MG-2715b (T008-T009, fresh parts of ac02, ac03).

## Phase 5: Convergence

- [X] T014 (2026-12-24, test-all-1.log: backlog.r8_442.ac02 passed; plant planted-2715-fresh-seconds-ignored.patch) Add a case to tests/r6/autonomy/stop/auto_fixed_point_check.cpp (ac02) in which the seconds budget ends the fresh phase: outcome `<repair>+budget_seconds`, freshOutcome `budget_seconds`, the best song kept, per FR-003 (partial)

## Gate 4c review (2026-12-25)

- T006 and T010 stay open: the stop rules are not read from a mock script and no script files were added (the in-memory runs in auto_fixed_point_check.cpp cover the behaviour); checklist second looks not done while these are open.

## Phase 6: Convergence

- [ ] T015 In src/orchestration/autonomy/autonomy_loop.cpp, when `stopPolicy.marksPhases()`, keep a run-best candidate updated (MG-761 objective, `improves` with margin 0, ties earliest) after iteration 0, after every repair candidate that passed the recheck and the recurrence guard (whether or not the selection took it) and after every fresh sample; start the fresh phase from it; at the end stage it once more with a `select` step when it is not the draft head, also when no fresh phase ran per FR-004, SC-003, US2/AC2 (contradicts)
- [ ] T016 In src/orchestration/autonomy/autonomy_loop.cpp, give fresh sample k the seed run seed + last + k (the sample's iteration number) per FR-003, SC-005, US2/AC4 (contradicts)
- [ ] T017 In tests/r6/autonomy/stop/auto_fixed_point_check.cpp ac02, add a case with a selector that refuses every candidate where a repair candidate is the run's best by the MG-761 objective and is kept, and change the seed case to expect the fresh seeds after the repair seeds with no seed shared by two evaluated songs; write plants R-g (the run-best ignores selection-refused candidates) and R-h (seed run seed + k) to C:/GIT/MidiGenesis-tmp/w-2715/ and show each turns ac02 red per FR-009, plan R-g/R-h (missing)
