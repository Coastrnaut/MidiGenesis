---
description: "Task list for MG-5352: plan edits over MCP say what a lock left out and how to go on"
---

# Tasks: Plan edits over MCP say what a lock left out and how to go on

**Input**: `specs/5352-mg-5352-mcp-plan-edits-name-locks/`. **Tests**: required and first.
**Rule**: a task is ticked only from a build or test log, which its line then names.

## Phase 1: User Story 1 - The assistant can say what is missing (P1, MVP)

**Goal**: the list in every answer. **Independent test**: test_mcp_edit. No setup or foundation is needed.

- [ ] T001 [US1] A locked note under a new one, through six tools, and an edit without one, in `tests/unit/test_mcp_edit.cpp` (FR-001 to FR-003)
- [ ] T002 [US1] Keep the list in `include/midigenesis/mcp/workspace.h` and `src/mcp/workspace.cpp` (FR-001)
- [ ] T003 [US1] The two functions in `src/mcp/tools/tool_support.h` and their calls in `src/mcp/tools/` (FR-001 to FR-003); the new text fields in `tests/ai/boundary/free-text-fields.tsv`

## Phase 2: User Story 2 - A refusal says how to go on (P2)

**Goal**: advice in the refusal. **Independent test**: test_mcp_edit.

- [ ] T004 [US2] A locked track, a locked section and an old revision in `tests/unit/test_mcp_edit.cpp`; `locks.refused` in the same file; a locked chord in `tests/unit/test_mcp_harmony.cpp` (FR-004 to FR-006)
- [ ] T005 [US2] `transactionRefusal` in `src/mcp/workspace.cpp`, used by the tools; the locked-bar refusal in `src/mcp/tools/harmony_tools.cpp` ends the same way; `lockRefusal` for `locks.refused` in `src/mcp/workspace.cpp` and `src/mcp/tools/` (FR-004, FR-005)

## Phase 3: Polish

- [ ] T006 Say it in `docs/mcp/README.md`
- [ ] T007 Renew `tests/fixtures/mcp/interop/tools.catalog.txt` and `tests/cli/studio/toolsafety/census.golden.json` with their own tools; only the eight tools differ
- [ ] T008 Build and run the test selection of `quickstart.md` green

## Dependencies

T001 and T004 first, then T002, then T003 (it reads T002's list) and T005; T006 at any time; T007 and T008 last, on the built program.

**In parallel**: T006 beside any other. T001 and T004 share a file, T002 and T005 too.

**Order of delivery**: story 1 alone is already useful (the missing notes are named); story 2 needs nothing of it.
