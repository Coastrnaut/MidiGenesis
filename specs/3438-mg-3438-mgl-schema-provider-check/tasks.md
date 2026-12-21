# Tasks: MGL schema provider check (MG-3438)

## Phase 1: Setup

- [ ] T001 Write RESUME.md in specs/3438-mg-3438-mgl-schema-provider-check/

## Phase 2: User Story 1 (P1)

- [ ] T002 [US1] Write tests/core_standalone/mgl_schema_provider_check.cpp: read docs/mgl/mgl-1.schema.json, checkProviderSchema, tally by category, assert refused and the pinned tally; accepted small schema; planted `minimum` and `oneOf` refused
- [ ] T003 [US1] Register core.mgl_schema_provider in tests/mgl_schema_provider.cmake and include it from tests/CMakeLists.txt

## Phase 3: Polish

- [ ] T004 Build mg_core_tests, run once to read the real tally, pin it, rerun; record results in quickstart.md
- [ ] T005 Delete RESUME.md

## Dependencies

T002 -> T003 -> T004.
