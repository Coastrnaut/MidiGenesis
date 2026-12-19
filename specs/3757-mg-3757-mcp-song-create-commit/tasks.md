# Tasks: MCP creates, revises and commits the song being written (MG-3757)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/session-song-tools.md, quickstart.md
**Tests**: requested (AC-1..AC-3, SC-001..SC-004).

## Phase 1: Foundational

- [x] T001 Declare SessionSong (id `g_` + 32 lowercase hex; title 1..200 chars; memory store; service; proposals) and SongProposal (id `q_` + 32 lowercase hex; base token; envelope; transaction JSON; diff summary), `Session::songs`, and createSong/openSong/reviseSong/commitSong in include/midigenesis/mcp/workspace.h
- [x] T002 Implement them in src/mcp/workspace.cpp: create (compile brief with the session limits, service create on a memory store, `writing` draft branch, first agent_patch commit), open (writing head), revise (applyTransaction with locks, compiledEnvelope, service stage, proposal within the candidate limit), commit (restricted session -> mcp.workspace.propose_only; service commit against the given token; proposal removed on success); songs count with open projects against maxOpenProjects

## Phase 2: User Story 1 - create, revise, commit by id (P1)

- [x] T003 [US1] Register workspace.create_song, workspace.open_song, workspace.revise_song, workspace.commit_song (schemas, capabilities and side effects per contracts/session-song-tools.md) in src/mcp/tools/workspace_tools.cpp
- [x] T004 [US1] tests/core_standalone/mcp_session_song_check.cpp (core.mcp_session_song_mg3757): the AC-1 run through the server's JSON-RPC handler, stale commit refused, no-op proposal refused, locked transaction refused, invalid brief, unknown ids; register in tests/workspace_bridges.cmake

## Phase 3: User Story 2 - no paths (P1)

- [x] T005 [US2] In the same check: scan the four tools' input and output schemas for path, file, dir, root or actor property names; scan every result text of the run for the session root and for drive or root path patterns

## Phase 4: User Story 3 - role-scoped sessions only propose (P1)

- [x] T006 [US3] In the same check: restrict a session (restrictSession with workspace.session, score.read, candidate.write), create and revise succeed, commit refused with mcp.workspace.propose_only and the head token unchanged

## Phase 5: Polish

- [x] T007 Update every fixture that lists the MCP tools (tool catalog, tool census goldens, free-text field list, tool counts) for the four new tools
- [x] T008 Build mg_mcp, midigenesis_mcp and the check; run core.mcp_session_song_mg3757, the mcp suite and the cli tool-catalog tests

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005, T006; T007 after T003; T008 last. MVP: Phases 1-2.

## Phase 6: Convergence

- [x] T009 In tests/core_standalone/mcp_session_song_check.cpp assert that every committed song revision is an agent_patch change on the writing branch and that the song's main branch head is unchanged after create, commit and refusals, per FR-007 (partial)
