# Implementation Plan: commit_song refuses a proposal made on an older song (MG-4736)

**Branch**: `feat/mg-4736-4737-lost-changes` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

`WorkspaceSessions::commitSong` (src/mcp/workspace.cpp) commits the whole song stored in a proposal against the revision that the caller
names. It never reads `SongProposal::baseToken`, the revision the proposal was made on. The fix reads the head of the song's writing
branch before the commit and refuses with `ws.service.stale` when it is not the proposal's own revision. Everything after that check
stays as it is.

**On main since MG-4670 (2026-12-31)**: the comparison is there. Only the check program, its registration and the research table are taken over.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: `WorkspaceService::snapshot`, `SongProposal` (MG-3757) | **Storage**: session
memory only | **Testing**: CTest; a Qt-free check program that sends real `tools/call` messages to `McpServer` | **Target Platform**:
Windows x64 first; no platform code | **Project Type**: MCP server library | **Performance Goals**: one snapshot read more per commit |
**Constraints**: no change to tools, parameters, tool descriptions, src/mcp/resources.cpp or the guides | **Scale/Scope**: one function

## Constitution Check

- I Platforms: plain C++20. PASS.
- II Qt-free core: mg_mcp has no Qt. PASS.
- III Offline and consent: no provider, nothing is sent. PASS.
- V Honest verification: the case is played through the server; the fault put back must turn the test red. PASS.
- Workspace: a stale change is refused and stores nothing; the one durable commit path is unchanged. PASS.
- Re-check after design: no violation.

## Project Structure

```text
src/mcp/workspace.cpp                              # commitSong: compare the proposal's own revision with the head
include/midigenesis/mcp/workspace.h                # the comment of commitSong names the refusal
tests/core_standalone/mcp_old_proposal_check.cpp   # mcp.mg4736.* through the server
tests/workspace_bridges.cmake                      # registers the check beside core.mcp_session_song_mg3757
```

**Structure Decision**: the check sits in `commitSong`, the only place that commits a session song's proposal, so every caller of the
class has it. The tool handler stays a thin layer.

## Order of the refusals in commitSong

1. unknown session, unknown song, propose-only session, unknown proposal (as before)
2. **new**: the proposal was made on another revision than the song's current one -> `ws.service.stale`
3. the caller names another revision than the current one -> `ws.service.stale` from the service (as before)
4. locks, no change and the other refusals of the service (as before)
