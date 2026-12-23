# Implementation Plan: MG-3953 A song refined over MCP can be proposed by its candidate id

**Branch**: `feat/mg-3948-3953-prompt-words` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The song server gets sessions in memory. The song of the workspace becomes an entry in the session's list of projects; when it is opened,
the session keeps the revision token. `song.propose` on that server takes `session_id` and `candidate_id` in place of `score`, takes the
candidate's score and goes on with the steps of a proposal by text.

## Technical Context

**Language/Version**: C++20 | **Dependencies**: mg_mcp, mg_core workspace and orchestration | **Storage**: sessions in memory; proposals
in the existing song workspace, no new stored format | **Testing**: `mcp.propose_candidate` (new, through the server's own message
handler), the existing song tool checks, the audit of the tools | **Target Platform**: Windows x64 of record, Linux and macOS |
**Constraints**: the existing entry of `song.propose` stays byte for byte for the roles inside the studio; no second save path |
**Scope**: about 120 lines and the check

## Constitution Check

- Qt-free core: mg_mcp and the server program only. PASS.
- Offline default: standard input and output only, no connection. PASS.
- One song service, no competing scores: a candidate is stored only through the existing draft-branch step; main changes only by the
  person's approval. PASS.
- Locks and permissions: the existing service check and the existing grant. PASS.
- Fixture preservation: no hash, grammar or stored format changes; the audit of the tools gets the new fields as an intended change. PASS.

Checked again after the design below: unchanged.

## Project Structure

```text
include/midigenesis/mcp/workspace.h, src/mcp/workspace.cpp        offerSong, song token of an opened project, discarded ids
src/mcp/tools/workspace_tools.cpp                                 the song in workspace.list_projects
include/midigenesis/mcp/song_workspace.h                          registerSongWorkspaceTools(r, ProposeInput)
src/mcp/tools/song_workspace_tools.cpp                            song.propose with a candidate
src/cli_ws/mcp_main.cpp                                           sessions for the song server
src/mcp/studio/studio_toolsafety_audit.cpp                        the audit reads the entry that the server offers
tests/core_standalone/mcp_propose_candidate_check.cpp             mcp.propose_candidate
tests/mcp/ws_stdio_flow_test.cpp                                  the chain over the pipe of the built server
docs/mcp/README.md, docs/cli/README.md                            the chain in words
```

Not changed on purpose: `workspace.revise_song`, the file server, the lock rules, the refinement.

## Complexity Tracking

None.
