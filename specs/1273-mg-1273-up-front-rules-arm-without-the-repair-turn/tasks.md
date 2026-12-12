# Tasks: Up-front rules arm without the repair turn (MG-1273)

**Input**: spec.md, plan.md, data-model.md, contracts/rule-arms.md
**Tests**: required (ledger AC-1, AC-2); planted failures inside the test.

## Phase 1: Test first

- [x] T001 [US1] [US2] Write `tests/core_standalone/plan_rule_arms_check.cpp`: plan names repair (max 1, repair_turn) and upfront (max 0, first_request), provider_calls 0, rule_text_identical true and extract(upfront first) == extract(repair request) == planRuleText(); repair first request digest == llmPlanRequestDigest(llmPlanRequest(base)); upfront first user turn == baseline + "\n\n" + rule text; planted one-line change in a copy of the upfront request -> read-back differs; scripted mock with a failing first reply -> repair arm 2 sends (1 repair turn), upfront 1 send, not accepted; passing first reply -> 1 send each, accepted; a planted non-mock provider -> refused orch.rule_arms.not_mock, 0 sends
- [x] T002 Register `core.plan_rule_arms` in `tests/prompt_kit.cmake` (PASS_REGULAR_EXPRESSION "plan_rule_arms_check: OK")

## Phase 2: Module

- [x] T003 [US1] Declare the API of contracts/rule-arms.md in `include/midigenesis/orchestration/plan_rule_arms.h`
- [x] T004 [US1] [US2] Implement `src/orchestration/plan_rule_arms.cpp` (schema "mg.plan.rule_arms/1", "max_repair_turns: 1" for repair and "0" for upfront)

## Phase 3: Verify

- [x] T005 Check QUIET; reconfigure and build through the build token; run `^core\.(plan_rule_arms|prompt_kit_plan|llm_song_plan)$` through the test pool; save `evidence/green.txt`

## Dependencies

T001-T002 then T003-T004 (one build: the test needs the header to compile; its planted cases are the red checks); T005 last. MVP: US1.
