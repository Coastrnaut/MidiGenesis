# Tasks: One plan is the same music through every door

**Input**: Design documents from `specs/4889-mg-4889-mcp-open-project-guard/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/

**Tests**: asked for by the task.

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: core.mg_4889.ac01_four_doors no. 5659, core.mg_4889.ac02_repairs_named no. 5658 and cli.pad_bass_guard_routes no. 1078 Passed. "g34d" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand on 2026-12-30.

## Phase 1: Setup

- [x] T001 (gate 32; g34d) Register the test program with its two cases in tests/workspace_bridges.cmake

## Phase 2: User Story 1 - The assistant works on the music that the person has (P1)

**Goal**: one plan, one note hash. **Independent test**: `core.mg_4889.*`.

- [x] T002 (gate 32; g34d) [US1] Test a stuck and a sound plan through all four doors in tests/core_standalone/one_plan_four_doors_check.cpp (FR-002, SC-001, SC-002)
- [x] T003 (gate 32; g34d) [US1] Test the named repairs, the unchanged answer without repairs and a regenerated draft in tests/core_standalone/one_plan_four_doors_check.cpp (FR-003, FR-004, SC-003)
- [x] T004 (gate 32; g34d) [US1] Set the guard on in `compilePlanFile` in src/mcp/workspace.cpp (FR-001)
- [x] T005 (gate 32; g34d) [US1] Keep the repairs with the open project in include/midigenesis/mcp/workspace.h and src/mcp/workspace.cpp; "empty when nothing was repaired; replaced with the project when a changed file is opened again" (FR-003)
- [x] T006 (gate 32; g34d) [US1] Add and describe `pad_bass_repairs`, "present only when at least one line was repaired", in src/mcp/tools/tool_support.h and src/mcp/tools/workspace_tools.cpp (FR-003, FR-004, FR-006)

## Phase 3: Polish

- [x] T007 (independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-494-b.md, sha256 edaf57e0d3; gate 38, run 20261231T112840Z, no. 5684 and 5683 Passed) Build, run `ctest -R "mg_4889|mg_4887|mcp|new_songs_guarded|engine_that_played|engine_callers"`, show the plants red and no golden song or pinned hash changed (FR-005, SC-004) (decision 494: judged by the reader's report reads-494-b.md; no red run seen)
- [x] T008 (gate 32; g34d) Renew the pinned schema line of `workspace.open_project` and `generator.apply` in tests/fixtures/mcp/interop/tools.catalog.txt with the built program, together with those of MG-4887

## Dependencies

T004 before T005 and T006. T007 and T008 need the shared build.

## Parallel example

None: the tasks touch the same few files.

## Implementation strategy

One story, one increment.
