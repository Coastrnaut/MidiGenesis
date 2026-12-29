# Implementation Plan: An assistant hears when its plan is not the music any more

**Branch**: `feat/mg-4887-4889-mcp-true-music` (MG-4887) | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4887-mg-4887-mcp-plan-is-the-music/spec.md`

## Summary

`workspace.open_song` compares the song with its plan through the existing rule of `mgl::decompile(song, plan)` and adds the exact
notes when they differ. For plan files, one check in the tool registry runs before every tool that names an open project or a
candidate: it reads the file, and refuses, warns or stays silent.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang for the Linux and macOS CI)

**Primary Dependencies**: mg_mcp (`src/mcp`), mg_core (`src/mgl/decompiler.cpp`, unchanged)

**Storage**: session memory only; files are read, never written

**Testing**: CTest, one Qt-free program with one case per acceptance group, driven through the real tool registry and temporary files

**Target Platform**: Windows x64 (record), Linux and macOS (development CI)

**Project Type**: MCP server over a Qt-free core library

**Performance Goals**: an unchanged file costs one read and one hash (at most 1 MiB) for each call; only a changed one is compiled

**Constraints**: `src/mcp/resources.cpp`, the guides and all tool descriptions stay byte for byte; no path in any answer

**Scale/Scope**: 6 source files, 1 new test file

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++ and CMake only | pass |
| II Local-first, deterministic core | no network; no Qt | pass |
| III Safe optional integrations | no provider is touched | pass |
| IV Verified MIDI correctness | the notes text is compiled again in the test and compared note by note | pass |
| V Proportionate verification | one plant per acceptance group | pass |
| VI Honest quality | the answers stop giving old music as current | pass |
| VII Provenance and privacy | the private refusal comes first; no title, name or path from the file is quoted | pass |
| Studio 2.0 | drafts are kept; nothing is overwritten | pass |

Post-design re-check: unchanged, pass.

## Design by FR

| FR | Where | Change |
|---|---|---|
| FR-001..003 | `WorkspaceSessions::openSong` in `src/mcp/workspace.cpp`; `openSong` in `src/mcp/tools/workspace_tools.cpp` | the plan mirror is taken out of a copy of the score, then `mgl::decompile(copy, plan)`; the note `mgl.decompile.plan_not_used` means "does not match"; `notes_from` pages through the text |
| FR-004..006, FR-010 | `WorkspaceSessions::planFileNews` (new), called in `ToolRegistry::call` after the arguments are checked and before the tool runs | see [contracts/plan-file.md](contracts/plan-file.md) |
| FR-007 | `WorkspaceSessions::openProject`; `loadPlanFile` taken out of it | a changed file replaces the open project; the earlier state is shared by the candidates made from it (`Candidate::madeFrom`) |
| FR-008, FR-009 | `planDifference` (new, `src/mcp/workspace.cpp`) | compares score fields; equal revisions are no difference |
| FR-011 | `support::withPlanNotice` | the field stands in the answer schemas of the three tools; descriptions unchanged |

## Project Structure

```text
include/midigenesis/mcp/workspace.h
src/mcp/workspace.cpp
src/mcp/tool_registry.cpp
src/mcp/tools/tool_support.h
src/mcp/tools/workspace_tools.cpp, edit_tools.cpp, export_tools.cpp
tests/core_standalone/mcp_plan_is_the_music_check.cpp, tests/workspace_bridges.cmake
```

**Structure Decision**: one check in the registry, because every tool passes there; a check in each tool would miss the next one.

## Complexity Tracking

None.
