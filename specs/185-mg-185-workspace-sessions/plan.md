# Implementation Plan: MG-185 Workspace sessions

**Branch**: `worktree-agent-a5acff6114b76b712` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `mg::mcp::WorkspaceSessions` (`workspace.h/.cpp`): validated allowed roots, per-session opaque ids (128-bit random), project
listing with link/junction containment checks, read-only open (parse + compile via existing MGL APIs, revision via
`mgl::revisionOf`), in-memory candidates produced only by `mgl::applyTransaction` (locks + base revision), bounded limits. Add
seven tools (`workspace.open_session|close_session|list_projects|open_project`, `candidate.create|list|discard`) to the built-in
registry (`workspace_tools.cpp`) with id-pattern input schemas, and wire `--root` in `midigenesis_mcp`. Mark threat T04's MG-185
mitigation implemented.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_mcp` (registry, server), `mg_core` MGL (`parseAny`, `compile`, `revisionOf`,
`loadTransactionJson`, `applyTransaction`, `diffProjects` via receipt), `std::filesystem`, `std::random_device`

**Storage**: none written; project files read (≤ 1 MiB) from allowed roots

**Testing**: `tests/unit/test_mcp_workspace.cpp` (QtTest; temporary directory fixture with two roots, a private folder, nested
and broken projects): root validation, opaque ids and relative names, ≥ 10 path-like id attempts, absolute-path scan of all
outputs, revisions, candidates (create/chain/list/discard, file unchanged, file count unchanged), locked chord and stale
revision refusals, cross-session isolation, limits, server wiring; MG-185 step in `mcp_check.cpp` (Qt-free); CTest
`mcp.stdio_bad_root` (invalid `--root` → exit 2, empty stdout)

**Target Platform**: Windows x64 Debug/Release/core-only

**Project Type**: library + executable option

**Constraints**: no writes, no sockets/process/shell; no absolute path in tool output; ids never derived from paths

**Scale/Scope**: 1 header, 2 sources, main.cpp option, 1 QtTest, docs and threat update

## Constitution Check

I PASS. II offline PASS. III toolservice only, core APIs reused PASS. IV locks enforced by the existing transaction API, original
files never overwritten PASS. V test-first PASS. VI no unsupported claims (symlink tests run only if the OS allows creating links;
otherwise containment is shown with ".." paths) PASS. VII PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/mcp/workspace.h     # NEW: WorkspaceConfig/Limits, ProjectEntry, OpenProject, Candidate, Session, WorkspaceSessions
src/mcp/workspace.cpp                   # NEW
src/mcp/workspace_tools.cpp             # NEW: seven tools + registerWorkspaceTools
src/mcp/tool_registry.cpp               # builtinRegistry() also registers workspace tools
src/mcp/main.cpp                        # --root → WorkspaceSessions; invalid root → exit 2
tests/unit/test_mcp_workspace.cpp       # NEW
tests/core_standalone/mcp_check.cpp     # + MG-185 step
tests/CMakeLists.txt                    # mcp.stdio_bad_root
tests/fixtures/mcp/interop/*.expected.jsonl  # tools/list goldens gain the workspace tools (reviewed)
docs/mcp/protocol.md, docs/security/threat-register.json (+ regenerated threat-model.md)
```

## Research citations

P6 "Stateful Tools" (explicit opaque handles with sufficient entropy and bounded lifetime, expiry errors as tool errors), S076
(state handles are not authentication; random, user-bound), P3 (servers must not rely on connection state → handles passed per
call), MG-159 transaction contract (locks, revisions).

## Gate

No arbitrary absolute path access and no cross-session mutation: `test_mcp_workspace`, `core.mcp_standalone`,
`mcp.stdio_bad_root`; Debug/Release/core gates; threat_check clean.

## Complexity Tracking

No violations.
