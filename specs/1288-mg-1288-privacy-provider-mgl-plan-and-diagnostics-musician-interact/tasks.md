# Tasks: Leave tempo and metre unset in the plan request unless stated (MG-1288)

**Input**: spec.md, plan.md, data-model.md, contracts/plan-brief-text.md, quickstart.md
**Tests**: requested by the acceptance (`backlog.cap_0002.ac01_leave_tempo_metre_unset_unless_state`).

## Phase 1: Setup

- [ ] T001 Register `plan_unstated_tempo_check` (mg_core_tests, links mg_core) as CTest `backlog.cap_0002.ac01_leave_tempo_metre_unset_unless_state` with PASS_REGULAR_EXPRESSION "plan_unstated_tempo_check: OK" in tests/composer.cmake (beside core.composer_brief)

## Phase 2: User Story 1 - The planner hears only what the musician said (P1)

**Goal**: no unchosen tempo or metre in the request; stated values and registered bytes unchanged.
**Independent test**: quickstart.md.

- [ ] T002 [US1] Write tests/core_standalone/plan_unstated_tempo_check.cpp: llmPlanRequest(planDraftFromBrief("A bright pop song.")) user text has no "Tempo:" and no "Metre:" (and no "120 BPM", no "4/4"); "at 84 BPM in 6/8" sends both; a tempo-only brief sends only the tempo; with defaults.planDecides = false the text equals the old text (both lines present); the stored brief equals planBriefText; the planted always-120-and-4/4 text fails the predicate
- [ ] T003 [US1] Change planBriefText in src/orchestration/plan_editing.cpp per the data-model table ("Tempo line left out when defaults.tempo && planDecides"; Metre the same with defaults.metre) and describe it on the declaration in include/midigenesis/orchestration/plan_editing.h
- [ ] T004 [US1] Build and run the new test with core.plan_editing, core.prompt_kit_plan, core.composer_brief and the llm song plan checks (`ctest -R "backlog\.cap_0002\.|plan|brief"`)

## Phase 3: Polish

- [ ] T005 Confirm no other caller relies on the unchosen lines (grep planBriefText) and note the result in this task

## Dependencies

T001 -> T002, T003 -> T004 -> T005. MVP = US1.

## Parallel opportunities

T002 and T003 are different files.
