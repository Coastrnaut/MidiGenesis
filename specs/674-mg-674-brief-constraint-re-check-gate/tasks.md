# Tasks: Brief-constraint re-check gate (MG-674, R6-017)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/recheck-and-decisions.md](contracts/recheck-and-decisions.md)
**Tests**: required (test-first): `core.r6_recheck_gate`, `core.r6_plan_brief_conflict`, `core.r6_plan_brief_scripted_approval`.

## Phase 1: Setup

- [X] T001 Register the three tests in tests/core/CMakeLists.txt (mg_core_tests programs from tests/r6/recheck/, PASS_REGULAR_EXPRESSION `<program>: OK`, every preset)

## Phase 2: Foundational

- [X] T002 Declare the public API (red-phase stubs): `BriefFieldStatus`, `RecheckResult`, `recheckBriefConstraints`, `recheckGate`, `IterationOptions::brief`, `IterationRound::recheck` in include/midigenesis/orchestration/critique_iteration.h; `kAcceptPlanValueFields`, `PlanValueDecision`, `planValueDecisions`, `applyPlanValueDecisions`, `planValueDecisionsJson`, the `adoptAndStart` overload with `acceptPlanValue` and `PlanAttemptView::planValueDecisions` in include/midigenesis/orchestration/llm_song_plan.h

## Phase 3: User Story 1 - re-check gate (P1)

**Independent test**: `core.r6_recheck_gate`.

- [X] T003 [P] [US1] Write tests/r6/recheck/recheck_gate_check.cpp: baseline song satisfying a brief (tempo 96, 4/4, C major, sections 4+4 bars); single-field breaks for tempo, metre, key (notes +5 semitones), length and sections each refused with `orch.recheck.broken` naming exactly that field; a two-field break naming both in order "tempo, metre, key, length, sections"; unsatisfied_before not refused; fixed accepted; not_stated for an unstated field; a notes-only edit kept; iterateCritique with `brief` records `recheck` per round; red against the stubs
- [X] T004 [US1] Implement recheckBriefConstraints/recheckGate in src/orchestration/critique_iteration.cpp through analysis::adherenceInstrumentJson (status values "kept | broken | unsatisfied_before | not_stated | fixed")
- [X] T005 [US1] Run the re-check per round in iterateCritique when `options.brief` is set (reject the round with reason `recheck: breaks <fields>`, store `recheck`, write it in iterationResultToJson)

## Phase 4: User Story 2 - conflict reported, brief kept by default (P1)

**Independent test**: `core.r6_plan_brief_conflict`.

- [X] T006 [P] [US2] Write tests/r6/recheck/plan_brief_conflict_check.cpp: mock reply 140 BPM 4/4 vs brief 84 BPM 3/4 gives two conflicts with notice text; no approval -> decisions brief_kept/default, draft unchanged; unknown name `key` refused with `orch.llmplan.accept_field`; duplicate names counted once; malformed plan value -> brief_kept/invalid_plan_value; red against the stubs
- [X] T007 [US2] Implement planValueDecisions, applyPlanValueDecisions and planValueDecisionsJson in src/orchestration/llm_song_plan.cpp

## Phase 5: User Story 3 - scripted approval recorded (P1)

**Independent test**: `core.r6_plan_brief_scripted_approval`.

- [X] T008 [P] [US3] Write tests/r6/recheck/plan_brief_scripted_approval_check.cpp: in-memory workspace, scripted planner, adoptAndStart with acceptPlanValue {tempo}: adopted draft 140 BPM and 3/4; `plan.llm.adopted` event `decisions` equal planValueDecisionsJson; attempt view reads them back; no interactive step; red against the stubs
- [X] T009 [US3] Implement the adoptAndStart overload (resolve, adopt via the existing path, record `decisions`) and the history read-back in src/orchestration/llm_song_plan.cpp

## Phase 6: Polish & cross-cutting

- [X] T010 Re-run `cmake --preset windows-msvc-ninja`, build agent-ninja-release (build token), test-count check (Total Tests: 3), run the named tests
- [x] T011 Write evidence under .autonomy/evidence/MG-674/ (command, exit code, log sha256, revision)
- [x] T012 Checklist count 0, full Release ctest after the final main merge (group run), final report (P9)

## Dependencies

T001, T002 -> T003, T006, T008 (tests, red) -> T004 -> T005; T007 -> T009; all -> T010 -> T011 -> T012.

## Parallel example

T003, T006, T008 (different files).

## Implementation strategy

MVP = US1 (the gate); US2 and US3 extend the Round 5 divergence path. Core-release build/tests are the lead gate's (B6).
