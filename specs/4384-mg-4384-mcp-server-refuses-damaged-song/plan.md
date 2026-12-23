# Implementation Plan: MG-4384 the MCP server refuses to write into a damaged song

**Branch**: `spec/mg-4384-mcp-damaged-song` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4384-mg-4384-mcp-server-refuses-damaged-song/spec.md`

## Summary

`midigenesis_ws_mcp` opens a song for writing with `--grant-propose` or `--grant-merge` and never runs the check that
`midigenesis_ws` runs before a write. The server gets the same check from one shared function in `mg_workspace_qt` (the
server may link only `mg_mcp` and `mg_workspace_qt`, src/cli_ws/CMakeLists.txt:33). It wraps the opened store in the
health guard. It runs the check once at start and again before every song-writing tool. When the check fails, the server
still starts and still reads, but refuses the song-writing tools with the check's code and words. `song.info` and the
start-up line say so.

## Technical Context

**Language/Version**: C++20, MSVC (Windows of record), GCC/Clang and Apple Clang on the development platforms

**Primary Dependencies**: mg_mcp (server, tool registry, song workspace tools), mg_workspace_qt (SQLite store, project
lock), mg_core workspace (WorkspaceService, HealthGuardedStore)

**Storage**: the song folder's SQLite database; nothing new is stored

**Testing**: QtTest programs in mg_qt_tests that start the real `midigenesis_ws_mcp` over its standard streams
(tests/mcp/grant_merge_branch_test.cpp pattern, `MG_WS_MCP_EXE`), and `wscli::run` in process for the
`midigenesis_ws command` comparison

**Target Platform**: Windows x64 (record), Linux x64 and macOS arm64 (development)

**Project Type**: command-line MCP host over one song folder

**Performance Goals**: the check runs once at start and once per song-writing call, as `midigenesis_ws` runs it once per
writing command; reading calls never run it

**Constraints**: same code and words as `midigenesis_ws` (FR-002); no byte of the stored files changes (FR-006); mg_core
stays Qt-free; no network; planted faults as patch files only

**Scale/Scope**: about 4 files of product code, 1 new header, 1 test program with 4 slots

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | pass: no new toolchain; the shared function lives in mg_workspace_qt, already linked |
| II Local-first, offline core | pass: mg_core unchanged in its links; no network; the server stays a local stdio program |
| III Modular engines, safe integrations | pass: the MCP grants are narrowed, never widened; reading stays open |
| V Proportionate, honest verification | pass: tests on the person's way (the real server process); each fault planted back as a patch |
| VII Provenance and privacy | pass: the words are fixed; no stored record bytes or note content in them (FR-008) |
| Studio 2.0 durable composition | pass: one workspace service, guarded store, no competing score; no write on a damaged song |

Post-design: unchanged (no new storage, no new dependency).

## Project Structure

### Documentation (this feature)

```text
specs/4384-mg-4384-mcp-server-refuses-damaged-song/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/mcp-damaged-song.md
├── checklists/
└── tasks.md            (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/workspace_qt/write_check.h   new: Status ws::recheckBeforeWrite(HealthGuardedStore&, SqliteWorkspaceStore&)
src/workspace_qt/write_check.cpp                 new: integrity -> guard.recheck (the words of midigenesis_ws on main)
src/workspace_qt/CMakeLists.txt                  add the file
include/midigenesis/mcp/server.h                 ServerOptions::songWriteCheck (std::function<Status()>)
src/mcp/protocol/server.cpp                      before a song.* tool of class candidate_write or project_mutation: run it; refuse
include/midigenesis/mcp/tool_registry.h          ToolContext::songSavingStopped (the last refusal, for song.info)
src/mcp/tools/song_workspace_tools.cpp           song.info adds "saving_stopped" {code, message} when set
src/cli_ws/mcp_main.cpp                          writer: HealthGuardedStore over the opened store, the service over it, check at start, start-up line
tests/mcp/mcp_damaged_song_test.cpp              new: the real server on a planted song (4 slots)
tests/mcp/CMakeLists.txt                         register backlog.mg_4384.*
docs/cli/README.md                               the midigenesis_ws_mcp paragraph names the refusal
```

**Structure Decision**: The check lives in one function in mg_workspace_qt that both hosts can reach. On main,
`midigenesis_ws` keeps its own calls, which give the same words. The MG-4050 merge moves its history check into
this function, and `midigenesis_ws` calls it from then on. The comparison test fails if the words drift apart.

## Complexity Tracking

None.
