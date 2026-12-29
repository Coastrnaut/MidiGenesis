# Implementation Plan: One plan is the same music through every door

**Branch**: `feat/mg-4887-4889-mcp-true-music` (MG-4889) | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4889-mg-4889-mcp-open-project-guard/spec.md`

## Summary

The one place where MCP compiles a plan file gets the option that the other three doors set. The repairs that the compiler
already reports are kept with the open project and stand in the answer of `workspace.open_project`.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang for the Linux and macOS CI)

**Primary Dependencies**: mg_mcp (`src/mcp`), mg_core (compiler and guard, unchanged)

**Storage**: session memory only

**Testing**: CTest; one Qt-free program that drives the tool registry and starts the real `midigenesis` and `midigenesis_ws`

**Target Platform**: Windows x64 (record), Linux and macOS (development CI)

**Project Type**: MCP server over a Qt-free core library

**Performance Goals**: no added compile; the guard's pass is the one that `mgl compile` runs

**Constraints**: `src/mcp/resources.cpp`, the guides and all tool descriptions stay byte for byte; no golden song or pinned hash changes

**Scale/Scope**: 4 source files, 1 new test file

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++ and CMake only | pass |
| II Local-first, deterministic core | no network; no Qt; same seed, same notes | pass |
| III Safe optional integrations | no provider is touched | pass |
| IV Verified MIDI correctness | note hashes compared through all four doors | pass |
| V Proportionate verification | one plant per acceptance group | pass |
| VI Honest quality | the answer names what was changed in the line | pass |
| VII Provenance and privacy | the answer names track and section, as the same field does in `generator.apply` | pass |
| Studio 2.0 | no stored song is touched | pass |

Post-design re-check: unchanged, pass.

## Design by FR

| FR | Where | Change |
|---|---|---|
| FR-001, FR-002 | `compilePlanFile` in `src/mcp/workspace.cpp` | the guard option is set; it serves the first opening and the opening after a change (MG-4887) |
| FR-003, FR-004 | `OpenProject::padBassRepairs`; `support::notePadBassRepairs`, `openProject` in `src/mcp/tools/workspace_tools.cpp` | the field `pad_bass_repairs` only when there is a repair; see [contracts/open-project.md](contracts/open-project.md) |
| FR-005 | see [research.md](research.md) | pinned plans compared with and without the guard |
| FR-006 | `support::withPadBassRepairs` | the field is described in the answer schema; the tool description is unchanged |

## Project Structure

```text
include/midigenesis/mcp/workspace.h
src/mcp/workspace.cpp
src/mcp/tools/tool_support.h, src/mcp/tools/workspace_tools.cpp
tests/core_standalone/one_plan_four_doors_check.cpp, tests/workspace_bridges.cmake
```

**Structure Decision**: the option is set where the plan is compiled, so no second compile of a plan file can miss it.

## Complexity Tracking

None.
