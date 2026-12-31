# Tasks: An assistant hears when its plan is not the music any more

**Input**: Design documents from `specs/4887-mg-4887-mcp-plan-is-the-music/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/

**Tests**: asked for by the task.

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: core.mg_4887.* no. 5652 to 5657, governance.r6_mcp_interop_structural no. 3731 and test_mcp_catalog no. 1337 Passed. "g34d" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand on 2026-12-30.

## Phase 1: Setup

- [x] T001 (gate 32; g34d) Register the test program with its six cases in tests/workspace_bridges.cmake

## Phase 2: Foundational

- [x] T002 (gate 32; g34d) Take the file loader out of `openProject`, keep the file's hash and give candidates their earlier state in include/midigenesis/mcp/workspace.h and src/mcp/workspace.cpp (FR-007)

## Phase 3: User Story 1 - The song's text and its music agree, or the assistant is told (P1)

**Goal**: no stored edit is lost without a word. **Independent test**: `core.mg_4887.ac01_*`.

- [x] T003 (gate 32; g34d) [US1] Test the three stored edits and a long song in tests/core_standalone/mcp_plan_is_the_music_check.cpp (SC-001)
- [x] T004 (gate 32; g34d) [US1] Compare plan and song and make the notes text in src/mcp/workspace.cpp (FR-001, FR-002)
- [x] T005 (gate 32; g34d) [US1] Add `plan_matches`, `plan_note`, `notes_mgl`, `notes_mgl_bytes`, `notes_next` and `notes_from` in src/mcp/tools/workspace_tools.cpp (FR-002, FR-003)

## Phase 4: User Story 2 - A changed plan file is noticed (P1)

**Goal**: no call uses the old music unnoticed. **Independent test**: `core.mg_4887.ac02_*`.

- [x] T006 (gate 32; g34d) [US2] Test opening again, the refusals, the drafts and the other states of the file in tests/core_standalone/mcp_plan_is_the_music_check.cpp (SC-002, SC-003, SC-004)
- [x] T007 (gate 32; g34d) [US2] Write `planDifference` and `planFileNews` in src/mcp/workspace.cpp (FR-004, FR-005, FR-006, FR-008, FR-009, FR-010, FR-012)
- [x] T008 (gate 32; g34d) [US2] Ask for the news before each tool runs in src/mcp/tool_registry.cpp (FR-004, FR-005, FR-006)
- [x] T009 (gate 32; g34d) [P] [US2] Describe `plan_notice` in the answers in src/mcp/tools/tool_support.h, workspace_tools.cpp, edit_tools.cpp and export_tools.cpp (FR-011)

## Phase 5: Polish

- [ ] T010 Build, run `ctest -R "mg_4887|mcp|engine_that_played"` and show each plant red (all SC)
- [x] T011 (gate 32; g34d) Renew the pinned schema lines of `edit.apply`, `export.midi`, `workspace.open_project` and `workspace.open_song` in tests/fixtures/mcp/interop/tools.catalog.txt with the built program, in the last commit

## Dependencies

T002 before T007. US1 and US2 are independent after T002. T010 and T011 need the shared build.

## Parallel example

T004 with T005 and T008 with T009 touch different files after T002.

## Implementation strategy

US1 alone already stops the loss of stored edits; US2 follows in the same branch.
