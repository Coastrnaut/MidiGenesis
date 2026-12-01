# Implementation Plan: MG-331 MCP bridge

**Branch**: `worktree-agent-adf6eb756eeebc91e` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `include/midigenesis/mcp/song_workspace.h` / `src/mcp/song_workspace_tools.cpp` (Qt-free toolservice layer):
`registerSongWorkspaceTools(ToolRegistry&)` registers `song.info`, `song.read`, `song.history` (capability
`score.read`, read only) and `song.propose` (`candidate.write`, candidate write). `ServerOptions` and `ToolContext`
gain a `ws::WorkspaceService* songWorkspace` that the host binds. Reads go through the shared command contract
(`ws::executeCommand` with `ws::hostActor(Host::Mcp)`) or the service snapshot; `song.propose` validates the token, the
score (canonical JSON) and the envelope and stores it with MG-329 `saveCandidate` as `agent:assistant` on a new draft
branch. The built-in registry is untouched (catalog documentation and existing tests unchanged). The person approves
MCP candidates with `StudioDocument::acceptStoredCandidate` / `ws::acceptStoredCandidate` (MG-329/330).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: MG-183 registry and schema validation, MG-196 permissions and audit, MG-199 quotas, MG-322
command contract, MG-329 candidate storage
**Testing**: `core.mcp_song_workspace_standalone` (all presets) driving `McpServer::handle`; existing MCP tests unchanged;
`governance.workspace_access` (no database access in src/mcp)
**Constraints**: closed input schemas (no actor/path/sql/branch fields); no approval, restore, merge or lock tools

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free / network-free | Pass (toolservice layer) |
| III Safe optional integrations | Pass: tools exist only when a host binds a workspace; launch grant required to write |
| VII Privacy | Pass: no paths in arguments or results; audit without arguments |
| Studio 2.0 | Pass: agent candidates on draft branches only; person approves |

## Project Structure

```text
include/midigenesis/mcp/song_workspace.h, src/mcp/song_workspace_tools.cpp     (new)
include/midigenesis/mcp/tool_registry.h (ToolContext.songWorkspace), include/midigenesis/mcp/server.h (ServerOptions.songWorkspace), src/mcp/server.cpp
tests/core_standalone/mcp_song_workspace_check.cpp, tests/workspace_bridges.cmake
docs/round3/research/mg-331-mcp-bridge.md
```
