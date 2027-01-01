# Implementation Plan: A sent song can say which version it was made from (MG-4772)

**Branch**: `feat/mg-4772-4773-made-from` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

One Qt-free check finds the named version in the history, compares its content hash with the current one and, when they differ, answers with
MG-4736's stale sentence and what would be lost. The six routes call it before they prepare anything. A second, smaller check does the same
for album revisions. The argument is read by the routes only and never reaches the store.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: `madeFromOlderVersion`, `newerNotesGone`, `describeNotesGone` (MG-4736, MG-4737),
the plan comparison of `changedSinceDraft`, `WorkspaceService::history`, `AlbumService::history` | **Storage**: none new; reads stored
versions | **Testing**: CTest, through the command contract, the MCP server, the studio command table and `midigenesis_ws` in process |
**Target Platform**: Windows x64 first; no platform code | **Project Type**: core library, command lines and MCP server | **Performance
Goals**: one history read, and one stored version read when the versions differ; nothing without the argument | **Constraints**: no text,
format or hash changes | **Scale/Scope**: 6 routes

## Constitution Check

- I Platforms: plain C++20. PASS.
- II Qt-free core: all in mg_core and the Qt-free command lines. PASS.
- III Offline and consent: only stored versions are read. PASS.
- V Honest verification: every route has its own test and its own planted fault. PASS.
- Workspace: one commit path, unchanged; the check only refuses, before anything is written. PASS.
- Re-check after design: no violation.

## Project Structure

```text
include/midigenesis/workspace/made_from.h, src/workspace/made_from.cpp   # the two checks
include/midigenesis/workspace/changed_since_draft.h                      # planChangesBetween, shared with MG-4737
src/workspace/commands.cpp                       # change.commit, change.stage: madeFrom
src/mcp/tools/song_workspace_tools.cpp           # song.propose: made_from
src/mcp/tools/authoring_tools.cpp                # mgl.compile_candidate: made_from
src/cli/studio/studio_plan.cpp, studio_core.cpp  # plan apply --made-from
src/cli_ws/ws_cli.cpp                            # album set --made-from
docs/cli/README.md                               # one sentence per command
tests/cli/studio/reports/made_from_check.cpp     # the song routes, one test each
tests/workspace_qt/test_mg4772_ws_album.cpp      # midigenesis_ws album set
```

**Structure Decision**: a check of its own and not a new field of the service's change request: the service compares tokens, and the
argument must not look like something that is stored.
