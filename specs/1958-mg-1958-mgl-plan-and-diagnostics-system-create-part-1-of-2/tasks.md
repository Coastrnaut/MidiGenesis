# Tasks: Loop refused and limit-stop counts, and an optional repeat-fail stop (MG-1958)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/loop-counts.md

## Phase 1: Setup

- [x] T001 Create RESUME.md in specs/1958-mg-1958-mgl-plan-and-diagnostics-system-create-part-1-of-2/ (done, next, commands)

## Phase 2: Foundational

- [x] T002 Declare LoopCounts {briefId, refused, limitStop, repeatFailStop, repeatFail (optional)}, `LoopRun::counts`, `LoopOptions::briefId`, `LoopProgress::repeatFailures`, BriefLoopCounts {briefId, runs, refused, limitStops, repeatFailStops} and `sumLoopCountsByBrief` in include/midigenesis/orchestration/autonomy_loop.h
- [x] T003 Add `std::optional<int> repeatFail` to StopRules and append "repeat_fail" to kStopRuleNames in include/midigenesis/orchestration/autonomy_stop.h

## Phase 3: User Story 1 - counts per run and per brief (P1)

**Independent test**: refused equals the refusal steps of the run; limit stop on max_iterations; per-brief sums.

- [x] T004 [US1] In src/orchestration/autonomy/autonomy_loop.cpp compute counts at finish from the steps (an iteration counts once when its repair step or its recheck step has a code; limit stop for max_iterations, budget_requests, budget_seconds, budget_cost, budget_evaluations), carry briefId, add `counts` to LoopRun::toJson, implement sumLoopCountsByBrief (sorted by brief id)

## Phase 4: User Story 2 - repeat-fail stop (P2)

- [x] T005 [US2] In src/orchestration/autonomy/autonomy_loop.cpp track the fault key (check id, track, bars) of each iteration and whether it kept a candidate; fill `repeatFailures` before every stop check; record repeatFail and repeatFailStop in the counts
- [x] T006 [US2] In src/orchestration/autonomy/autonomy_stop.cpp validate repeatFail "2..64" and fire "repeat_fail" after "cancelled" when repeatFailures >= repeatFail
- [x] T007 [US2] In src/cli/studio/studio_auto.cpp accept `repeat_fail` in stopFrom, add "repeat_fail" to runOutcomes and the params description, set o.briefId = sha256Hex of the brief (else plan or mock script) file text, add `counts` to runResult and the output schema

## Phase 5: Tests

- [x] T008 Write tests/r6/autonomy/stop/loop_counts_check.cpp: counts equal the run's refusal steps on an unmet run (with at least one not-better selection, and a planted counter that counts not-better is detected), a tempo-breaking hook run refuses every iteration, limit stop on max_iterations, satisfied run has 0; repeat_fail off gives max_iterations with the same steps as before (compared with a run without the field), on with 2 stops at iteration 2 with outcome repeat_fail; a planted policy with the rule on by default changes the off run and is detected; 1 and 65 refused with orch.auto.loop.options; per-brief sums for two briefs
- [x] T009 Register `ai.loop_refused_limit_counts` in tests/core/CMakeLists.txt after core.r6_auto_stop_rules (PASS "loop_counts_check: OK", TIMEOUT 600) and the dropped-list row

## Phase 6: Polish

- [x] T010 Build mg_core_tests and midigenesis through the token; run `ctest -R "loop_refused_limit_counts|r6_auto|auto_cli|interface_index|r6_test_honesty"`; regenerate catalogues (cmake/regen_generated.cmake) and the interface index; evidence/run.md; delete RESUME.md

## Dependencies

T002-T003 → T004 → T005-T006 → T007 → T008-T009 → T010.

## Phase 7: Convergence

- [x] T011 Add the CLI test cli.auto_loop_counts (tests/cli/auto_loop_counts.cmake, registered beside cli.auto_regressions_refused in tests/cli/CMakeLists.txt): `studio auto run` on the mock breaking_repair script reports result.counts (refused 2, limit_stop 1, repeat_fail null, brief = SHA-256 of the script file), `--stop {"repeat_fail":2}` is accepted, `repeat_fail` 1 is refused with exit 2 per FR-005 (partial)
