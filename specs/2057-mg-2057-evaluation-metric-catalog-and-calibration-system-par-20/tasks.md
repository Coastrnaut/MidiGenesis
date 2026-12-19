# Tasks: MG-2057 The MCP score reader reads draft branches through the shared handler

**Input**: Design documents from `specs/2057-mg-2057-evaluation-metric-catalog-and-calibration-system-par-20/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/song-read-draft.md, quickstart.md
**Tests**: requested by the spec (FR-007, test `mcp.score_reader_draft`).

## Phase 1: Setup

- [ ] T001 Register the check program `mcp_score_reader_draft_core_check` (links mg_mcp, `mg_apply_flags`) and the CTest `mcp.score_reader_draft` with PASS_REGULAR_EXPRESSION `mcp_score_reader_draft_check: OK` in tests/workspace_bridges.cmake, next to the MG-331 check

## Phase 2: Foundational

- [ ] T002 Write the test harness in tests/core_standalone/mcp_score_reader_draft_check.cpp: in-memory workspace store, a person-side DocumentBridge seeding main (one Lead track, 4 notes), an McpServer with `registerSongWorkspaceTools` bound to the workspace and the `candidate.write` launch grant, and a draft branch made the product way: `song.propose` of main's score with one added Lead note and one changed pitch, whose answer names the `candidate_branch` (so main and the draft differ)

## Phase 3: User Story 1 - An assistant reads a draft branch over MCP (P1)

**Goal**: `song.read {branch: <draft>}` answers with the draft head. **Independent test**: the draft read shows the draft's notes; the default read shows main's.

- [ ] T003 [US1] In tests/core_standalone/mcp_score_reader_draft_check.cpp assert: `song.read` with the draft name and `include_score` returns `branch` = draft name, the draft head revision, and a summary whose note count is 5 (main has 4) and a score text whose Lead pitches are the draft's; `song.read` without branch returns main's head; `song.history` of the draft lists the draft head first; every branch head is unchanged after the reads (FR-002, FR-006, SC-001)
- [ ] T004 [US1] In src/mcp/tools/song_workspace_tools.cpp change `read` to run the shared command `snapshot.read {branch}` through the existing `command()` helper (assistant actor, `score.read` grant unchanged) instead of calling the service's snapshot directly (FR-001)
- [ ] T005 [US1] In src/mcp/tools/song_workspace_tools.cpp build the answer from the command result: `branch` = result.branch.name, `revision` = result.revision, `revision_token` = result.token, `plan_state` = result.planState, `summary` from `compositionFromJson(result.score)`, `score` = result.score dumped only when `include_score` is true; output schema unchanged (FR-003, FR-005a)

## Phase 4: User Story 2 - Both routes give the same answer (P1)

**Goal**: the command-line route (shared command with the command-line actor) and MCP agree. **Independent test**: field-by-field equality and one shared refusal code.

- [ ] T006 [US2] In tests/core_standalone/mcp_score_reader_draft_check.cpp read the draft and main through `ws::executeCommand(makeCommand("snapshot.read", {branch}), hostActor(Host::Cli))` and assert equality with MCP `song.read` of branch name, revision, token, plan state and canonical score text (FR-004, SC-002)
- [ ] T007 [US2] In tests/core_standalone/mcp_score_reader_draft_check.cpp read an unknown branch on both routes and assert both refuse with the same error code and no branch head moved; then mark the store read-only and assert the draft still reads on both routes with the same fields (FR-005, SC-003, Edge Cases)
- [ ] T008 [US2] In tests/core_standalone/mcp_score_reader_draft_check.cpp add a planted case: an MCP-style reader that ignores the branch and reads main must fail the draft assertion of T003 (the ledger's fail text "The MCP reader reads only main")

## Phase 5: Polish

- [ ] T009 Build `mcp_score_reader_draft_core_check` and `mcp_song_workspace_core_check` and run `ctest -R "^(mcp\.score_reader_draft|core\.mcp_song_workspace_standalone)$"` plus the mcp suite (`-R "^mcp\."`), through the build and test tokens (SC-004)
- [ ] T010 Update the song.read comment in src/mcp/tools/song_workspace_tools.cpp to name MG-2057 and the shared handler

## Dependencies

T001 → T002 → (T003, T004 → T005) → (T006, T007, T008) → T009 → T010. US2 needs US1's handler change (T004-T005).

## Parallel examples

T003 (test) and T004 (handler) touch different files and can be written in parallel.

## Implementation strategy

MVP is US1 (T001-T005); US2 adds the route-equality and refusal checks in the same test file.
