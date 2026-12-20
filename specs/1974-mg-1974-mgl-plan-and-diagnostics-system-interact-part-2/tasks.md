# Tasks: Long plans by outline, then detail per section (MG-1974)

**Input**: [plan.md](plan.md), [spec.md](spec.md), [contracts/outline-plan.md](contracts/outline-plan.md), [data-model.md](data-model.md)

## Phase 1: Setup

- [x] T001 Confirm the request, digest and check API in include/midigenesis/orchestration/llm_song_plan.h and the provider API in include/midigenesis/ai/provider.h

## Phase 2: Foundational

- [x] T002 Declare OutlinePlanOptions (outlineMaxTokens default 4096, detailMaxTokens default 1024, maxHarmonies default 32), OutlinePlanStep, OutlinePlanResult (reasons record_refused, send_failed, outline_truncated, detail_truncated, detail_missing, too_many_harmonies, plan_refused) and planByOutline in include/midigenesis/orchestration/long_plan.h
- [x] T003 Add plan.outline v1 and plan.detail v1 to the catalogue in src/orchestration/prompt_kit.cpp

## Phase 3: User Story 1 - A long song is planned in pieces that each fit (P1)

**Independent test**: `ai.long_plan_outline`

- [x] T004 [US1] Implement planByOutline (outline request, harmony names, detail requests, assembly, check, write-ahead record, stop reasons) in src/orchestration/long_plan.cpp
- [x] T005 [US1] Pin plan.outline v1 and plan.detail v1 in tests/core_standalone/prompt_kit_check.cpp and regenerate tests/fixtures/pins-manifest.json with cmake/goldens_update.cmake
- [x] T006 [US1] Write tests/mgl/long_plan_outline_check.cpp (planted provider with a token allowance: one-shot truncated, outline mode complete and checked; request count; write-ahead refusal; truncated outline and missing detail stop with their reasons) and register ai.long_plan_outline in tests/mgl/CMakeLists.txt

## Phase 4: Polish

- [x] T007 Build mg_core_tests and run ai.long_plan_outline and core.prompt_kit

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007.

Note (T005, 2026-12-20): pins added; the pins-manifest writer refused on unrelated pre-existing unclassified files and check-pins shows no drift for prompt_kit_check.cpp.
