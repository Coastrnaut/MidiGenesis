# Tasks: MG-2709 MGL grammar as an optional plan prompt reference

**Input**: Design documents from `specs/2709-mg-2709-plan-prompt-mgl-grammar/`
**Tests**: requested (SC-001..SC-004, ai.mg2709_plan_grammar).

## Phase 1: Setup

- [X] T001 Confirm the residual: `git grep -n mglGrammarEbnf src/orchestration` has 0 hits; record in specs/2709-mg-2709-plan-prompt-mgl-grammar/research.md R3

## Phase 2: User Story 1 - opt-in grammar block (P1)

**Independent Test**: ai.mg2709_plan_grammar.

- [X] T002 [US1] Add `bool grammar = false;` (MG-2709) to PlanPromptOptions in include/midigenesis/orchestration/llm_song_plan.h
- [X] T003 [US1] Add catalogue entry `{"plan.grammar", 1, ..., "MG-2709", kPlanGrammarV1}` with a one-sentence header ending in a line feed (reference for statement forms; adds no rule; the plan rules above win) in src/orchestration/prompt_kit.cpp
- [X] T004 [US1] In llmPlanRepairRequest (src/orchestration/llm_song_plan.cpp), after the lessons block: `if (options.grammar && version != kPlanPromptVersionMg593) r.system += "\n\n" + render("plan.grammar", 1, {}) + mgl::mglGrammarEbnf();`
- [X] T005 [P] [US1] Write tests/mgl/mg2709_plan_grammar_check.cpp: for versions 2..7 and plan + repair requests, on == off + "\n\n" + header + mglGrammarEbnf(), same user turns and maxTokens, digests differ; off digests equal a default-options request; version 1 unchanged with the option; lessons + grammar order; default `PlanPromptOptions{}.grammar == false`
- [X] T006 [US1] Register ai.mg2709_plan_grammar in tests/mgl/CMakeLists.txt (mg_test_program mg_core_tests mg2709_plan_grammar_check)
- [X] T007 [US1] Add the plan.grammar v1 pin to tests/core_standalone/prompt_kit_check.cpp (existing pins untouched)

## Phase 3: Polish

- [X] T008 Planted fault: ignore the option in llmPlanRepairRequest; record that ai.mg2709_plan_grammar fails in specs/2709-mg-2709-plan-prompt-mgl-grammar/evidence/planted-fault.md
- [X] T009 Build mg_core_tests and run `ctest -R "^ai\.(mg2709_plan_grammar|prompt_kit_lessons|prompt_kit_ranges)$|^core\.(prompt_kit|prompt_kit_plan)$"`; record in evidence/tests.md; add a core-step row if the gate's core filter drops the new test

## Dependencies

T001 → T002 → T003 → T004 → T006 → T007 → T008 → T009; T005 beside T003/T004.
