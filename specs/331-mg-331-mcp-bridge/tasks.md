# Tasks: MG-331 MCP bridge

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/song-workspace-tools.md, quickstart.md
**Tests**: required (constitution V; SC-001..SC-003)

## Phase 1: Setup

- [X] T001 Write docs/round3/research/mg-331-mcp-bridge.md and register S525 in docs/research/sources.json and docs/research/source-register.md; run `python -I scripts/research_check.py`

## Phase 2: Foundational

- [X] T002 Declare `registerSongWorkspaceTools` in include/midigenesis/mcp/song_workspace.h; add `songWorkspace` to `ToolContext` (include/midigenesis/mcp/tool_registry.h) and `ServerOptions` (include/midigenesis/mcp/server.h); pass it in src/mcp/server.cpp
- [X] T003 Write tests/core_standalone/mcp_song_workspace_check.cpp and register `core.mcp_song_workspace_standalone` (links mg_mcp) in tests/workspace_bridges.cmake; red build into .autonomy/evidence/MG-331/red.log

## Phase 3: User Story 1 - read and propose only (P1)

- [X] T004 [US1] Implement song.info, song.read, song.history (score.read; through `ws::executeCommand` with `hostActor(Host::Mcp)` or the service snapshot) in src/mcp/song_workspace_tools.cpp
- [X] T005 [US1] Implement song.propose (candidate.write; `base_revision` pattern `^w1-[0-9]+-[0-9a-f]{64}$`; reason 1..500; closed schema) storing via `ws::saveCandidate` on `assistant/c-<seq>[-n]` as `agent:assistant` in src/mcp/song_workspace_tools.cpp
- [X] T006 [US1] Check cases: reads with default grants; propose denied without grant and audited; forbidden extra arguments; stale, locked, malformed token, invalid score, read-only refusals with nothing written; unbound server refusal, in tests/core_standalone/mcp_song_workspace_check.cpp

## Phase 4: User Story 2 - person approves (P1)

- [X] T007 [US2] Check cases: `ws::acceptStoredCandidate` installs the candidate (hash equal, author user); a second approval is stale, in tests/core_standalone/mcp_song_workspace_check.cpp

## Phase 5: User Story 3 - existing MCP unchanged (P2)

- [X] T008 [US3] Check that `builtinRegistry()` has no song tools; run existing MCP tests (`mcp`, `test_mcp_*`) and `governance.workspace_access`, assertion in tests/core_standalone/mcp_song_workspace_check.cpp

## Phase 6: Polish

- [X] T009 Release build, targeted ctest, core-only build/test, access and research checks; logs in .autonomy/evidence/MG-331/
- [X] T010 Update the MCP row of docs/round3/adr/0001-workspace.md with MG-331

## Dependencies

T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010. Optional real validation with an external MCP
host is separate and not claimed.
