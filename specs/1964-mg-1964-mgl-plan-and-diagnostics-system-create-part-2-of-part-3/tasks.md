# Tasks: Full typed diagnostics in plan repair turns (MG-1964)

**Input**: [plan.md](plan.md), [spec.md](spec.md), [contracts/repair-turn.md](contracts/repair-turn.md), [data-model.md](data-model.md)

## Phase 1: Setup

- [x] T001 Confirm the repair-turn call sites (llmPlanRequest callers) in src/orchestration/llm_song_plan.cpp and src/orchestration/plan_rule_arms.cpp

## Phase 2: Foundational

- [x] T002 Add `plan.repair` v3 text (placeholders FAILED_CHECKS, CONFLICT_SET, REJECTED_PLAN, LINT_REPORT) and its catalogue row (source MG-1964) in src/orchestration/prompt_kit.cpp; v1 and v2 unchanged

## Phase 3: User Story 1 - The model sees everything it needs (P1)

**Independent test**: `ai.repair_turn_payload`

- [x] T003 [US1] Declare `PlanRepairPayload` (reasons, advisories, rejectedMgl, lintText), `planConflictSetText` and `llmPlanRepairRequest` (a separate name, so existing `{}` calls of llmPlanRequest stay unambiguous) in include/midigenesis/orchestration/llm_song_plan.h
- [x] T004 [US1] Implement the conflict set ("distinct by (code, where); a soft pair equal to a hard pair is dropped; at most 20 lines per label") and the v3 rendering for prompt versions 2 and 3 in src/orchestration/llm_song_plan.cpp; v1 path byte for byte unchanged
- [x] T005 [US1] Pass `check.advisories` and `check.sentMgl` from `SongSessionPlanner::receive` into the repair request in src/orchestration/llm_song_plan.cpp
- [x] T006 [US1] Write tests/mgl/repair_turn_payload_check.cpp (scripted mock provider: invalid first plan with a hard reason and a soft advisory; the second recorded request carries message, hint, rejected plan, hard and soft lines; duplicates once; v1 turn unchanged) and register `ai.repair_turn_payload` in tests/mgl/CMakeLists.txt

## Phase 4: User Story 2 - Bounded and honest (P2)

- [x] T007 [US2] Quote at most 16384 bytes cut at a UTF-8 boundary with "(N bytes left out)", and "The reply held no MGL plan." for empty text, in src/orchestration/llm_song_plan.cpp; cover both cases in tests/mgl/repair_turn_payload_check.cpp

## Phase 5: Polish

- [x] T008 Add the `plan.repair` v3 pin in tests/core_standalone/prompt_kit_check.cpp (no earlier pin changed) and update the repair comment in tests/core_standalone/songwriter_guide_check.cpp
- [x] T009 Regenerate tests/fixtures/pins-manifest.json with its writer (cmake -DCLASS=pins -P cmake/goldens_update.cmake)
- [x] T010 Build mg_core_tests and run ai.repair_turn_payload, core.prompt_kit, core.songwriter_guide, core.llm_song_plan, core.prompt_kit_plan, core.plan_rule_arms

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008 → T009 → T010. US2 builds on US1's renderer.

## Implementation strategy

MVP = US1 (T001-T006); US2 adds the bounds; polish keeps the pins honest.

Note (T009, 2026-12-20): the writer (`cmake -DCLASS=pins -P cmake/goldens_update.cmake`) was run and refused on unrelated files of main that no rule classifies (pre-existing); `mg_repo_check goldens check-pins` reports no count drift for tests/core_standalone/prompt_kit_check.cpp, so the manifest needs no change for this id.
