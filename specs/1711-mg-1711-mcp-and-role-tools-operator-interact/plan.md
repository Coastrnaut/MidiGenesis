# Implementation Plan: MG-1711 MCP and role tools, operator: interact

**Branch**: `feat/r7-g133-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`ServerOptions` gains `unlistedTools`: names the server leaves out of its tools/list reply while still dispatching calls
(so a call keeps its permission refusal). `mcp::songHostUnlistedTools(proposeGranted)` returns `{"song.propose"}`
without the grant and nothing with it; `midigenesis_ws_mcp` sets the option from it (one line). A Qt-free check builds
the host's server in process (song workspace tools registered, options from the helper) and reads tools/list: without
the grant `song.propose` is absent and the read tools present; with it `song.propose` is listed; a call without the
grant is refused naming candidate.write. The planted mode skips the helper and must be caught.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_mcp | **Storage**: none
**Testing**: CTest, mg_core_tests check with planted mode | **Target Platform**: Windows x64 (Linux/macOS dev)
**Constraints**: midigenesis_mcp listing and catalogue unchanged (option empty by default); offline
**Scale/Scope**: 4 product files (small), 1 test source, 2 tests

## Constitution Check

- Qt-free core and mg_mcp: pass. Typed tools only, no new tool: pass. Goldens: unchanged (default empty set).
- Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/mcp/server.h, src/mcp/protocol/server.cpp       # unlistedTools
include/midigenesis/mcp/song_workspace.h, src/mcp/tools/song_workspace_tools.cpp  # songHostUnlistedTools
src/cli_ws/mcp_main.cpp                                              # options.unlistedTools = ...
tests/core_standalone/ws_host_listing_check.cpp, tests/mcp/CMakeLists.txt
```

## Complexity Tracking

None.
