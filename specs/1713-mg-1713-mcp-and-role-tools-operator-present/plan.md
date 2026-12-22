# Implementation Plan: MG-1713 MCP and role tools, operator: present

**Branch**: `feat/r7-g133-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

1. `errorOutcome(message, path)` (src/mcp/tool_registry.cpp) keeps its structured issue but sets the text to the
   message, plus `\n<path>` when a path is given, so the message is not repeated as a "(root): message" line.
   `issuesOutcome` for argument validation is unchanged (lead line plus one line per issue).
2. `ServerOptions::permissionHint` (default: the current "The user can grant candidate.write or export.render when
   starting the server (midigenesis_mcp --grant CAP); project.mutate is never granted to tools." sentence) is appended
   to the permission refusal in src/mcp/protocol/server.cpp when the missing capabilities include candidate.write;
   other refusals keep the default sentence. `mcp::songHostPermissionHint()` returns "Start midigenesis_ws_mcp with
   --grant-propose to allow proposals (candidate.write)."; the host sets it.
3. src/cli_ws/mcp_main.cpp: `--workspace` and `--grant-merge` with no value, an empty value or a value starting with
   `--` print `midigenesis_ws_mcp: <option> needs a value` and return 2.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_mcp, mg_test_harness | **Testing**: CTest
**Target Platform**: Windows x64 (Linux/macOS dev) | **Constraints**: offline; general server text unchanged; goldens
unchanged (no golden holds a single-message error) | **Scale/Scope**: 5 product files (small), 2 test sources, 4 tests

## Constitution Check

Qt-free mg_mcp: pass (the AC-3 driver links only the harness and runs the Qt host as a child). Typed tools only: pass.
Post-design re-check: pass.

## Project Structure

```text
src/mcp/tool_registry.cpp; include/midigenesis/mcp/server.h; src/mcp/protocol/server.cpp
include/midigenesis/mcp/song_workspace.h; src/mcp/tools/song_workspace_tools.cpp; src/cli_ws/mcp_main.cpp
tests/core_standalone/ws_host_messages_check.cpp; tests/scripts/ws_mcp_option_value_check.cpp; tests/mcp/CMakeLists.txt
```

## Complexity Tracking

None.
