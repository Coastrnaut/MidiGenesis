# Implementation Plan: MCP creates, revises and commits the song being written, by id

**Branch**: `feat/mg-3743-3763-genre-gen` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

Each MCP workspace session gains session songs: a song id maps to an in-memory song workspace (a memory store and the
song workspace service, created by the service's own `create`) with a `writing` draft branch. Four tools:
`workspace.create_song` (compile the brief, commit it on `writing` as the assistant's first version),
`workspace.open_song` (head token, plan text, summary), `workspace.revise_song` (MGL transaction on the head, locks
enforced, staged by the service, kept as a proposal) and `workspace.commit_song` (the service's validated atomic commit
against the given token; refused for restricted sessions).

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_mcp (WorkspaceSessions, tool registry), mg_core_workspace (WorkspaceService,
MemoryWorkspaceStore, plan bridge `compiledEnvelope`), mgl (parser, compiler, transaction)
**Testing**: new Qt-free `core.mcp_session_song_mg3757` driving the real McpServer through JSON-RPC lines (AC-1..AC-3,
stale, no-op, unknown ids, invalid brief, schema path scan); the MCP tool catalog fixtures and census goldens that list
every tool are updated; the cli/mcp suites run.
**Constraints**: no path in any argument or result; nothing on disk; Qt-free; existing tools unchanged.

## Constitution Check

- II Qt-free: mg_mcp stays Qt-free: PASS. III Offline/security: no file, no network, opaque ids, the person's main branch
  untouched, agents only agent_patch on a draft branch (service rule): PASS. Durable single workspace (Round 3 rules):
  commits go through the service's atomic commit: PASS. V tests: PASS. VII planted fixtures: PASS.

## Project Structure

```text
include/midigenesis/mcp/workspace.h        SessionSong, SongProposal; Session::songs; WorkspaceSessions methods
src/mcp/workspace.cpp                      createSong, openSong, reviseSong, commitSong
src/mcp/tools/workspace_tools.cpp          four tool registrations
tests/core_standalone/mcp_session_song_check.cpp  core.mcp_session_song_mg3757
tests/workspace_bridges.cmake              test registration
tool catalog fixtures (tests/resources/mcp/interop/tools.catalog.txt and the goldens that list tools)
```

## Design

- SessionSong { id "g_"+32 hex, title, unique_ptr<MemoryWorkspaceStore>, WorkspaceService, map<proposal id, SongProposal> }.
  Counts against maxOpenProjects together with open projects; proposals against maxCandidates together with candidates.
- create: parse + compile (same limits as openProject); WorkspaceService::create(store, title) as the person's empty
  workspace; createBranch("writing", Draft, "main", agent); compiledEnvelope(head envelope, plan, composition); commit
  kind agent_patch on `writing` with provider {"mcp-local-stdio","host-assistant-unreported"}, actor hostActor(Mcp).
- open: snapshot("writing") -> token, plan text (planViewOf), summary (tracks, notes).
- revise: project from the head (plan document + composition) -> mgl::applyTransaction (lock check) -> compiledEnvelope
  -> service.stage (validation only) -> proposal {id "q_"+32 hex, base token, envelope, diff summary}.
- commit: restricted session -> `mcp.workspace.propose_only`; unknown proposal -> `mcp.workspace.unknown_proposal`;
  service.commit({branch writing, baseToken given, envelope, agent_patch}); service errors pass through
  (ws.service.stale, ws.service.noop); the proposal is removed on success.

## Complexity Tracking

None.
