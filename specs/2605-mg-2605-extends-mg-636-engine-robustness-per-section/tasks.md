# Tasks: Fallback records keep the refusal stage and code (MG-2605)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/fallback-record.md](contracts/fallback-record.md)

## Phase 1: Setup

- [X] T001 Register CTest `backlog.r8_332.ac01_validation_and_compiler_codes_separate` (driver `fallback_stage_check`, pass text `fallback_stage_check: OK`, timeout 300) in tests/core/CMakeLists.txt
- [X] T002 [P] Add the sorted dropped-list row in tests/governance/gate_core_step/core-step-dropped-tests.tsv if the name is outside the core filter

## Phase 2: Foundational

- [X] T003 Declare and implement `refusalStage(code)` ("validation" when the code begins `registry.`, else "engine") and `EngineFallback::stage` in include/midigenesis/generators/engine_limits.h and src/generators/engine_limits.cpp; set it in `runWithFallback`

## Phase 3: User Story 1 - Tell an input mistake from an engine limit (P1)

**Independent test**: planted refusals of both stages through the fallback, success and silent; a compiled plan's row and announcement.

- [X] T004 [US1] Add `FamilyFallback::stage` in include/midigenesis/mgl/compiler.h and fill it in src/mgl/compiler.cpp
- [X] T005 [US1] Check steps (engine stage, validation stage incl. unknown engine, compile row vs announcement code, no record on success, silent case keeps code and stage, rule on sample codes) in tests/core_standalone/fallback_stage_check.cpp

## Phase 4: Polish

- [X] T006 Build `mg_core_tests`; run the check and `core.engine_robustness`
- [X] T007 Interface index and test-honesty governance checks

## Dependencies

T003 before T004, T005. T002 parallel.

## Implementation strategy

Single story; MVP is the whole feature.
