# Implementation Plan: A damage message names the version and its date

**Branch**: `fix/history-damage` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

One Qt-free helper in the workspace library turns a damaged object's hash into words: the newest version that uses it
(commit sequence number, id, commit date, its names), the damaged part and the number of versions. Four places append those
words to the message they already show, keeping code, exit value and the existing text: `midigenesis_ws` refusals
(`refuse()`), the `validate` and `health` problem lines, the studio command core (`studio_core.cpp` `fail`, the path of
the `studio` command on a stored song), the MCP song tools of `midigenesis_ws_mcp --workspace DIR`, the answer of
`midigenesis_ws command`, and the studio window's song open
(`StudioDocument` attach errors, shown by the start screen and the status bar).

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core workspace (store, service), Qt only in the CLI, studio and SQLite store
**Storage**: the song's SQLite workspace, read only; nothing is written
**Testing**: one core check (MemoryWorkspaceStore `corruptBlobForTest`), one command-line test file (command line and studio
command), one studio window test; each with a planted fault (hash only)
**Target Platform**: Windows x64 (runs of record), Linux and macOS (development)
**Project Type**: desktop app + command line + MCP
**Performance Goals**: one pass over the song's revisions and naming events per report (a song has at most a few
thousand versions; well under a second)
**Constraints**: mg_core stays Qt-free; codes and exits unchanged; no score or plan content in the words
**Scale/Scope**: 1 new header + 1 new source in mg_core, 4 call places, 4 tests

## Constitution Check

| Principle | Check |
|---|---|
| Qt-free core | the helper lives in src/workspace (mg_core), uses only the store interfaces |
| Offline, privacy | no network; words carry ids, dates, numbers, the person's version names and fixed part names only |
| Durable workspace | read only: a reader snapshot, no write transaction |
| Stored songs replay unchanged | nothing is stored; only messages change |
| Locks, approvals | not touched |
| Owned files | none of the brief's owned files (song_session_workspace.cpp, candidate files, service.cpp approvals) is edited; service.cpp only gains a public wrapper of the existing name fold |

Gate: pass. Re-check after design: pass (no new dependency, no schema change).

## Project Structure

```text
include/midigenesis/workspace/damage_context.h     # new: DamageContext, damageContext, damageWords, withDamageContext
src/workspace/damage_context.cpp                    # new (mg_core_workspace)
include/midigenesis/workspace/service.h             # + versionNamesOf(StoreReader&, WorkspaceId) wrapper
src/workspace/service.cpp                           # wrapper over activeNames
src/cli_ws/ws_cli.cpp                               # Ctx.dir; refuse(); validate/health lines
src/cli/studio/studio_core.cpp                      # fail(): append when a project store is open
src/gui/document.cpp                                # attachWorkspace: append on damage errors after the store opens
tests/core_standalone/damage_context_check.cpp      # core.damage_context (backlog.mg_4114.ac02_newest_and_count)
tests/cli/ws_provider/test_mg4114_damage_cli.cpp    # backlog.mg_4114.ac01_command_line, ac03_codes_and_exits,
                                                    # ac01_studio_command (the `studio` command), ac01_mcp (the real
                                                    # midigenesis_ws_mcp server), fr001_command_route
src/mcp/tools/song_workspace_tools.cpp              # the song tools' error replies carry the words
tests/gui/test_damage_names_version.cpp             # backlog.mg_4114.ac01_studio_window
docs/cli/README.md                                  # validate/health and refusal wording
```

**Structure Decision**: the helper sits beside the store in mg_core so the CLI, the studio command core, the MCP song
tools and the studio window call the same function and print the same words.

## Complexity Tracking

None.
