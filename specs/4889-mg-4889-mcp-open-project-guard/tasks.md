# Tasks: One plan is the same music through every door

**Input**: Design documents from `specs/4889-mg-4889-mcp-open-project-guard/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/

**Tests**: asked for by the task.

## Phase 1: Setup

- [ ] T001 Register the test program with its two cases in tests/workspace_bridges.cmake

## Phase 2: User Story 1 - The assistant works on the music that the person has (P1)

**Goal**: one plan, one note hash. **Independent test**: `core.mg_4889.*`.

- [ ] T002 [US1] Test a stuck and a sound plan through all four doors in tests/core_standalone/one_plan_four_doors_check.cpp (FR-002, SC-001, SC-002)
- [ ] T003 [US1] Test the named repairs, the unchanged answer without repairs and a regenerated draft in tests/core_standalone/one_plan_four_doors_check.cpp (FR-003, FR-004, SC-003)
- [ ] T004 [US1] Set the guard on in `compilePlanFile` in src/mcp/workspace.cpp (FR-001)
- [ ] T005 [US1] Keep the repairs with the open project in include/midigenesis/mcp/workspace.h and src/mcp/workspace.cpp; "empty when nothing was repaired; replaced with the project when a changed file is opened again" (FR-003)
- [ ] T006 [US1] Add and describe `pad_bass_repairs`, "present only when at least one line was repaired", in src/mcp/tools/tool_support.h and src/mcp/tools/workspace_tools.cpp (FR-003, FR-004, FR-006)

## Phase 3: Polish

- [ ] T007 Build, run `ctest -R "mg_4889|mg_4887|mcp|new_songs_guarded|engine_that_played|engine_callers"`, show the plants red and no golden song or pinned hash changed (FR-005, SC-004)
- [ ] T008 Renew the pinned schema line of `workspace.open_project` and `generator.apply` in tests/fixtures/mcp/interop/tools.catalog.txt with the built program, together with those of MG-4887

## Dependencies

T004 before T005 and T006. T007 and T008 need the shared build.

## Parallel example

None: the tasks touch the same few files.

## Implementation strategy

One story, one increment.
