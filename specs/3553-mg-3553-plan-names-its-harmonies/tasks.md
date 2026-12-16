# Tasks: A plan declares a harmony before it uses it (MG-3553)

**Input**: spec.md, plan.md, research.md, contracts or data model beside this file. Brought up to date with `/speckit-tasks` on 2026-12-13; numbers from before stay, new tasks have higher ones.

Setup and shared ground: nothing to do, the feature uses what exists.

## Phase 1: User Story 1 - The repair says which names exist (P1, first useful step)

**Independent test**: a scripted model answers first with a plan that uses an undeclared harmony, then with the corrected plan

- [x] T001 [US1] Planted plan, corrected plan, "none declared" and the untouched requests in `tests/core_standalone/prompt_kit_plan_check.cpp` (SC-001)
- [x] T003 [US1] Declared names in the hint, rule in the first turn: `src/orchestration/llm_song_plan.cpp` (FR-001 to FR-004)

## Phase 2: User Story 2 - The first request states the rule (P1)

**Independent test**: read the first request of the app

- [x] T002 [US2] Text `plan.names.user` in `src/orchestration/prompt_kit.cpp` with its pin in `tests/core_standalone/prompt_kit_check.cpp` (FR-001, SC-002)

## Phase 3: Finish

- [x] T004 Compile
- [x] T006 A case with a long list (it was there already) of names ("and N more") in `tests/core_standalone/prompt_kit_plan_check.cpp`
- [x] T005 Run the tests. Run deferred to the final test run. _[ran: core.prompt_kit_plan, core.prompt_kit Passed in gate 4 (MG-1000 run 20261215T024320Z, f9c3f0e7d) and gate 6 (MG-1000 run 20261215T072418Z, 9deed70b4) test-product.log; ticked by the ledger helper after checking both logs]_

## Order

T001 before T002 and T003; T003 before T006. A test is written before the code that it checks. The first phase alone is of use to a person.

## Phase 4: Convergence

- [x] T007 End the list of names at 150 characters with the commas counted: `src/orchestration/llm_song_plan.cpp`, case in `tests/core_standalone/prompt_kit_plan_check.cpp` per Clarifications (partial)
