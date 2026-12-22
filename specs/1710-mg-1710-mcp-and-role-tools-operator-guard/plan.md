# Implementation Plan: MG-1710 MCP and role tools, operator: guard

**Branch**: `feat/r7-g133-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

AC-2 is a residual: `mgl.lint` already answers ok false for unreadable plans and for lint/engine errors (MG-619,
MG-1258); a Qt-free check proves it through the MCP registry with an unreadable plan, a rule-breaking plan and a valid
control. AC-3 adds two launch checks to `midigenesis_ws_mcp --grant-merge`: a path-like name (empty, `.` or `..`
segment, leading or trailing `/`) is refused while reading arguments; after the workspace opens, a name that is not an
existing non-archived branch is refused, both with exit 2 and nothing on stdout. A Qt test drives the real executable on
a fresh workspace.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_mcp (registry), mg_core workspace service, Qt (workspace host and QProcess test)
**Storage**: a fresh SQLite song workspace in a temporary directory (test only)
**Testing**: CTest; mg_core_tests (lint) and mg_qt_tests (launch) with PASS_REGULAR_EXPRESSION
**Target Platform**: Windows x64 (Linux/macOS dev)
**Project Type**: stdio server + library
**Performance Goals**: each launch refusal within 20 s
**Constraints**: offline; MCP catalogue unchanged; change in mcp_main.cpp kept small (shared with slot 3)
**Scale/Scope**: 1 product file, 2 test sources, 2 tests

## Constitution Check

- Qt-free core: pass (product change is in the Qt host; the lint check links mg_mcp only).
- Typed MCP tools only, projects by id: pass (no tool added; the grant is a launch flag naming a branch, not a path).
- Offline: pass. Goldens: unchanged. Post-design re-check: pass.

## Project Structure

```text
src/cli_ws/mcp_main.cpp                          # path-like + existence checks for --grant-merge
tests/core_standalone/mgl_lint_invalid_check.cpp # new (AC-2)
tests/mcp/grant_merge_branch_test.cpp            # new Qt test (AC-3)
tests/mcp/CMakeLists.txt                         # registrations
```

## Complexity Tracking

None.
