# Tasks: Autonomous production loop controller (MG-758, R6-091)

**Input**: spec.md, plan.md, contracts/autonomy-loop.md, data-model.md, research.md, quickstart.md
**Tests**: required (test-first): `core.r6_auto_loop`, `core.r6_auto_loop_draft_only`, `core.r6_auto_loop_recheck`,
`core.r6_auto_loop_mock_scripts`.

## Phase 1: Setup

- [X] T001 Create directories tests/r6/autonomy/loop/ and tests/r6/autonomy/scripts/ and a README line in tests/r6/autonomy/scripts/README.md naming the schema `mg.auto.mock_script/1` and the five scripts
- [X] T002 Declare the public API of contracts/autonomy-loop.md in include/midigenesis/orchestration/autonomy_loop.h (LoopOptions with "maxIterations 1..64, default 8", "recurrence ceiling 0..1", "provider must be a mock"; LoopCheck, LoopEvaluation, LocatedFault, LoopCandidate, LoopProgress, FaultLocator, CandidateSelector, StopPolicy, LoopStep, LoopRun, MockScript, AutonomyLoop) with an empty src/orchestration/autonomy_loop.cpp so the tests compile and fail

## Phase 2: Foundational

- [X] T003 Add the defaulted `pendingRequests` parameter to `AutonomousMode::admit` in include/midigenesis/orchestration/autonomous_mode.h and src/orchestration/autonomous_mode.cpp (requests + pending + 1 > maxRequests stops with `calls`; existing callers unchanged)
- [X] T004 Shared test fixture tests/r6/autonomy/loop/auto_loop_common.h: memory workspace with a seeded main, a draft branch, an autonomous session started by the person (StepClock, fixed ids), helpers to read frozen R6-004 songs and sidecars, the main head token and the draft head revision
- [X] T005 Register the four tests in tests/core/CMakeLists.txt (mg_core_tests programs, PASS_REGULAR_EXPRESSION `<name>: OK`, TIMEOUT 600), re-run `cmake --preset windows-msvc-ninja`

## Phase 3: User Story 1 - bounded loop against the brief (P1)

Goal: plan -> realise -> check -> locate -> repair -> select -> stage -> stop on a frozen song. Independent test: `core.r6_auto_loop`.

- [X] T006 [US1] Write tests/r6/autonomy/loop/auto_loop_check.cpp first: (a) a frozen song (R6-004 main-NN) with a located `max_pitch` constraint its seed realisation fails ends `satisfied` or `max_iterations` with at most 8 repair iterations, step sequence starts plan, realise, check, stage and every repair is `repair` of the located track; (b) a constraint already met -> `satisfied` after iteration 0, no repair step; (c) a brief whose tempo differs from the plan -> `plan_faults_only`, no repair; (d) maxIterations 1 with an unmeetable constraint -> `max_iterations`; (e) not autonomous, not started and non-draft sessions refused with `orch.auto.mode`, `orch.auto.not_started`, `orch.auto.loop.not_draft` and nothing written; options outside range refused `orch.auto.loop.options`; a session paused by a candidate hook mid-run ends `not_admitted`; (f) two fresh workspaces, same seed -> byte-identical staged revisions and step-record JSON; the resample arm runs too; (g) a locked located track -> repair refused `lock`, excluded track -> `excluded`
- [X] T007 [US1] Implement evaluateLoopSong in src/orchestration/autonomy_loop.cpp: `brief.<field>` from scoreVsTargets (not stated -> no check; distance |margin|, sections count difference or 1), `chord_fit.<track>` (threshold 0.5, located to first..last onset bar), `located.<nn>` via constraintDistance; recurrence (exactRecurrence vs ceiling), seam song values; checks sorted by id; satisfiedHard, failedDistance rounded to 6 decimals
- [X] T008 [US1] Implement the defaults FirstFailedLocator, GreedySelector (betterLexicographic), FixedIterationsStop in src/orchestration/autonomy_loop.cpp
- [X] T009 [US1] Implement AutonomyLoop::run in src/orchestration/autonomy_loop.cpp: preconditions, plan from text, realise, stage iteration 0 (DocumentBridge on the draft + stage checkpoint), iterations (session re-read each iteration -> not_admitted) with stop/satisfied/plan_faults_only, lock and exclusion checks against the draft head, located repair (regenerate_phrase seed + i, span hash), resample arm, step record, LoopRun::toJson
- [X] T010 [US1] Run `core.r6_auto_loop` until it passes

## Phase 4: User Story 2 - accepted main never changes (P1)

Independent test: `core.r6_auto_loop_draft_only`.

- [X] T011 [US2] Write tests/r6/autonomy/loop/auto_loop_draft_only_check.cpp first: for the frozen-song run and every script, main head token and main history length equal before and after, `mainBefore == mainAfter` in the run record, the draft head equals the last staged revision, the session has no promotion decision after the run, and a person's later promote still works (the loop never blocks the person)
- [X] T012 [US2] Make the run read the main token before and after and write only through the draft bridge in src/orchestration/autonomy_loop.cpp; run the test until it passes

## Phase 5: User Story 3 - re-check guards every staged revision (P1)

Independent test: `core.r6_auto_loop_recheck`.

- [X] T013 [US3] Write tests/r6/autonomy/loop/auto_loop_recheck_check.cpp first: a candidate hook that moves the tempo -> refused `orch.recheck.broken` (step `recheck`, broken list names `brief.tempo`), draft head unchanged; a hook that breaks a satisfied located constraint -> refused naming the added constraint `located.01`; a regressing candidate -> `select` with `not_better`; a candidate over the recurrence ceiling -> refused `orch.auto.loop.recurrence`; every staged revision re-evaluated keeps every hard check satisfied by its predecessor
- [X] T014 [US3] Implement the full re-check (R6-017 recheckBriefConstraints plus previously satisfied hard checks), the recurrence guard and the selection reasons in src/orchestration/autonomy_loop.cpp; run the test until it passes

## Phase 6: User Story 4 - authored mock scripts (P2)

Independent test: `core.r6_auto_loop_mock_scripts`.

- [X] T015 [P] [US4] Author tests/r6/autonomy/scripts/good_plan.json, refusal.json, malformed_mgl.json, breaking_repair.json, regressing_repair.json (schema `mg.auto.mock_script/1`, expected outcome and step sequence each)
- [X] T016 [US4] Write tests/r6/autonomy/loop/auto_loop_mock_scripts_check.cpp first: each script runs through a ScriptedModelProvider (mock) and ends with exactly its expected outcome and steps; the refusal and malformed scripts stage nothing; a run of good_plan with request limit 0 ends `not_admitted` with code `orch.auto.limit`; a non-mock provider is refused `orch.auto.loop.options`; two runs of each script are byte-identical; every run's record labels the provider `mock`; transcripts written to the evidence path given as argument
- [X] T017 [US4] Implement mockScriptFromJson and the provider path (admit with pendingRequests before every request, plan request, refusal -> plan_refused, malformed -> plan_malformed, provider repairs, refusal on a repair -> no_candidate, no resend) in src/orchestration/autonomy_loop.cpp; run the test until it passes

## Phase 7: User Story 5 - same seed, same run (P2)

- [X] T018 [US5] Covered by T006(f) and T016 (same-seed identity of the frozen-song run and of every script); add a different-seed run in auto_loop_check.cpp that records the seeds in its repair steps

## Phase 8: Polish

- [X] T019 Test-count check: `ctest --preset agent-ninja-release -N -R "^(core\.r6_auto_loop|core\.r6_auto_loop_draft_only|core\.r6_auto_loop_recheck|core\.r6_auto_loop_mock_scripts)"` gives Total Tests: 4
- [X] T020 Run the named tests in Release through the build token; core-release is built and tested by the lead's gate (B6: agents never build windows-msvc-core*)
- [X] T021 Pins and honesty: new test files with 64-hex literals get pins classes (goldens_update CLASS=pins); the tests run under mg_core_tests (covered by the `test-runners` honesty entry)
- [X] T022 Evidence under .autonomy/evidence/MG-758/: auto-loop-transcripts.jsonl and a run record (command, exit code, log sha256, revision)
- [X] T023 Checklist count 0 (`grep -c "\- \[ \]" specs/758-mg-758-autonomous-production-loop-controller/checklists/*.md`) and final report

## Dependencies

Setup -> Foundational -> US1 -> (US2, US3, US4 in any order) -> US5 -> Polish. T015 is parallel to T011..T014.

## Implementation strategy

MVP = US1 (the loop on a frozen song). US2 and US3 add the guards that make the result safe to keep; US4 pins process
faults; US5 is the determinism proof.

## Phase 9: Convergence

- [X] T024 Align spec FR-004 with the plan decision that the realised key is reported, not repaired (not attributable to one track; key faults are handled by the person or a later plan revision) per FR-004 (contradicts)
- [X] T025 Add a locked-section and a locked-note case (person locks them on the draft mid-run; later repairs refused `lock`) to tests/r6/autonomy/loop/auto_loop_check.cpp per FR-007 (partial)

## Phase 10: Red-team follow-up (MG-756 red team M2, M3, M5; lead 2026-12-06)

- [X] T026 Seam metrics are E29 held-out guards, never optimised: `isHeldOutGuardMetric`, located seam constraints refused (`orch.auto.loop.options`), loopObjective ignores them, recorded values checked not all 1, in src/orchestration/autonomy_loop.cpp, src/orchestration/autonomy_stop.cpp and tests/r6/autonomy/loop/auto_loop_check.cpp per FR-013
- [X] T027 Declared objective set and E29 guard set with `checkObjectiveGuardDisjoint`; CTest `core.r6_auto_objective_guard` (clean passes, planted overlap fails) in tests/r6/autonomy/loop/auto_objective_guard_check.cpp and tests/core/CMakeLists.txt per FR-014
