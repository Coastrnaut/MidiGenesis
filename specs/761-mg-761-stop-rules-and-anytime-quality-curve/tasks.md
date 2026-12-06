# Tasks: Stop rules and anytime-quality curve (MG-761)

**Input**: Design documents from `specs/761-mg-761-stop-rules-and-anytime-quality-curve/`
**Prerequisites**: plan.md, spec.md, contracts/stop-rules.md, data-model.md, research.md, quickstart.md; MG-758 implemented (loop, StopPolicy interface)

**Tests**: requested (test-first): `core.r6_auto_stop_rules`, `core.r6_auto_anytime_curve`.

## Phase 1: Setup

- [ ] T001 Bind MG-761 in the ledger (`mg_ledger bind MG-761`) and confirm MG-758's loop builds in build/windows-msvc-ninja/Release

## Phase 2: Foundational

- [ ] T002 Declare `StopRules`, `validateStopRules`, `LoopObjective`, `loopObjective`, `improves`, `RuleStopPolicy`, `checkLoopState` in include/midigenesis/orchestration/autonomy_stop.h per contracts/stop-rules.md ("patience (>= 1, default 2), margin (finite, >= 0, default 0.01), maxIterations (1..64, default 8), evaluationBudget (>= 1, optional)")
- [ ] T003 Add `AnytimeRecord`, `StateCheck` and `LoopRun::anytime`/`stateCheck`, `LoopProgress::providerRepairs` to include/midigenesis/orchestration/autonomy_loop.h; JSON keys `anytime` and `state_check`
- [ ] T004 Register src/orchestration/autonomy_stop.cpp in the mg_core source list (src/CMakeLists.txt or the orchestration list) and re-run `cmake --preset windows-msvc-ninja`

## Phase 3: User Story 1 - The loop stops for a named rule (P1)

**Independent test**: `core.r6_auto_stop_rules` - each of the 8 rules stops a scripted run at the predicted iteration with its name.

- [ ] T005 [US1] Write tests/r6/autonomy/stop/auto_stop_rules_check.cpp (core.r6_auto_stop_rules): one scripted run per rule with the predicted stop iteration, the tie case (earlier rule named), invalid settings refused with orch.auto.loop.options
- [ ] T006 [US1] Implement `loopObjective` (chebyshevScore over per-check values: satisfied 1, else 1/(1+distance), equal weights; no hard check -> 0) and `improves` in src/orchestration/autonomy_stop.cpp
- [ ] T007 [US1] Implement `RuleStopPolicy::stop` in the fixed order satisfied, budget_requests (only with provider repairs), budget_seconds, budget_cost (counted > max), budget_evaluations, patience, max_iterations, cancelled in src/orchestration/autonomy_stop.cpp
- [ ] T008 [US1] Change the loop order in src/orchestration/autonomy_loop.cpp: stop policy first, then the fallback `satisfied`; `FixedIterationsStop` checks satisfied itself; set `LoopProgress::providerRepairs`

## Phase 4: User Story 2 - Quality against compute (P1)

**Independent test**: `core.r6_auto_anytime_curve` - one record per iteration, non-decreasing counters and best-so-far, last point equals the selected revision, mock cost 0 labelled mock.

- [ ] T009 [US2] Write tests/r6/autonomy/stop/auto_anytime_curve_check.cpp (core.r6_auto_anytime_curve) over frozen-song runs and all five MG-758 mock scripts, two runs each identical (SC-004); optional EVIDENCE_JSONL argument
- [ ] T010 [US2] Append an `AnytimeRecord` after iteration 0 is staged and after every iteration in src/orchestration/autonomy_loop.cpp (elapsed seconds and counters from AutonomousMode::usage; cost 0, label offline|mock)

## Phase 5: User Story 3 - Completion checked against state (P1)

**Independent test**: inside `core.r6_auto_anytime_curve` - state check ok after every completed run; a person's draft edit after the run gives mismatch; nothing staged gives not_applicable.

- [ ] T011 [US3] Implement `checkLoopState` (re-read the draft head, re-evaluate, compare revision and satisfied count) in src/orchestration/autonomy_stop.cpp and call it at the end of the loop in src/orchestration/autonomy_loop.cpp
- [ ] T012 [US3] Add the planted-mismatch and not_applicable cases to tests/r6/autonomy/stop/auto_anytime_curve_check.cpp

## Phase 6: Polish

- [ ] T013 Register both tests in tests/core/CMakeLists.txt (TIMEOUT 600, PASS_REGULAR_EXPRESSION "<name>: OK"); count check `ctest -N -R` gives 2
- [ ] T014 Build Release through the build token and run both tests plus `^core\.r6_auto_loop` (MG-758 regressions)
- [ ] T015 Write evidence to .autonomy/evidence/MG-761/ (anytime-curves.jsonl, ctest log, command, exit code, sha256, revision)

## Dependencies

T001 -> T002..T004 -> US1 (T005..T008) -> US2 (T009, T010) -> US3 (T011, T012) -> T013..T015. US2 and US3 share the loop file, so they run in order.

## Parallel opportunities

T005 and T009 (test files) can be written beside T006/T007 (different files).

## Implementation strategy

MVP is US1 (named stops); US2 and US3 add the records and the state check to the same loop.
