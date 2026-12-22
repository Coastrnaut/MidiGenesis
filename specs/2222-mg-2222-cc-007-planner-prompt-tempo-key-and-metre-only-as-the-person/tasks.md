# Tasks: Planner prompt carries tempo, key and metre only as the person set them (MG-2222)

**Input**: Design documents from `specs/2222-mg-2222-cc-007-planner-prompt-tempo-key-and-metre-only-as-the-person/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/stated-values.md

**Tests**: requested by the ledger (AC-1, `backlog.cap_0581.ac01`).

## Phase 1: Setup

- [x] T001 Confirm the MG-1288 rule in src/orchestration/plan_editing.cpp (`planBriefText`) and src/composer/brief.cpp (`planDraftFromBrief`) is the one the helper mirrors; note it in RESUME.md of the feature folder

## Phase 2: Foundational

- [x] T002 Add `struct PlanStatedValues { bool tempo, metre, key; }` and `PlanStatedValues planStatedValues(const PlanDraft&)` with a comment naming MG-2222 to include/midigenesis/orchestration/plan_editing.h ("tempo = !defaults.tempo; metre = !defaults.metre; key = draft carries a key or the prose states one")
- [x] T003 Implement `planStatedValues` in src/orchestration/plan_editing.cpp using `ai::statedKeysInPrompt` (current grammar); no change to `planBriefText` or any request text

## Phase 3: User Story 1 - What I stated reaches the planner exactly (P1)

**Independent test**: 96 BPM in 7/8, structured 120 and 4/4, prose "at 120 BPM in 4/4" are sent exactly and marked stated.

- [x] T004 [US1] Create tests/core_standalone/plan_stated_values_check.cpp with the stated cases and the planted omission rule (drops a stated 120 BPM) that must fail the acceptance predicate
- [x] T005 [US1] Register `backlog.cap_0581.ac01` (program `plan_stated_values_check` in mg_core_tests, PASS_REGULAR_EXPRESSION "plan_stated_values_check: OK", TIMEOUT 300) in tests/composer.cmake

## Phase 4: User Story 2 - What I did not state is not invented (P1)

- [x] T006 [US2] Add to tests/core_standalone/plan_stated_values_check.cpp: no tempo/metre/key brief sends no Tempo, Metre or Key line and all marks false; "in D minor" prose is sent unchanged, key marked stated, no Key line; tempo word only is unstated

## Phase 5: User Story 3 - The plan never overrides what I stated (P2)

- [x] T007 [US3] Add to tests/core_standalone/plan_stated_values_check.cpp: a mock plan reply with TEMPO 120 and METER 4/4 checked by `orch::checkLlmPlanReply` against the 96 in 7/8 brief keeps 96 and 7/8 in the draft

## Phase 6: Polish

- [x] T008 Add a row for `backlog.cap_0581.ac01` to tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the core gate filter drops it (check how `backlog.cap_0002.ac01_leave_tempo_metre_unset_unless_state` is listed)
- [x] T009 Build `mg_core_tests` through the build token and run `ctest -R "^backlog\.cap_0(581|002)\.ac01"` plus the plan prompt tests (`plan_prompt|prompt_kit_plan|plan_honesty`) through the test token; record results in RESUME.md
- [x] T010 Delete RESUME.md of the feature folder in the last commit of the feature

## Dependencies

T001 → T002 → T003 → T004..T007 (same file, in order) → T005 → T008 → T009 → T010. No parallel tasks (one test file).

## Implementation Strategy

MVP is US1 (T001-T005); US2 and US3 extend the same test program.
