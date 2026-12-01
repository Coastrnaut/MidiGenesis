# Implementation Plan: MG-361 Role context

**Branch**: worktree branch (spec dir `361-mg-361-role-context`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Three parts, two of them in the Qt-free core and one in the MCP layer, which links only mg_core.

1. **Per-role tool sets** (`include/midigenesis/orchestration/role_tools.h`, `src/orchestration/role_tools.cpp`, mg_core). This is a versioned data table (`kRoleToolSetVersion = 1`) covering the 20 roles. Each entry lists an MCP tool name, its declared class (read, analyze or propose) and the optional parameters it offers.
   - Core rules: known roles only; at most 12 tools per set; empty sets for offline-only roles; propose entries only for roles that propose changes.
   - The table can be exported as JSON.
2. **Role context** (`include/midigenesis/orchestration/role_context.h`, `src/orchestration/role_context.cpp`, mg_core). `buildTaskContext(baseSnapshot, task, options)` produces a deterministic, bounded JSON with these fields:
   - `task`, `base` (revision id, token and content revision) and `scope`
   - `notes`: notes retrieved for each scope track and bar range, using MG-220 `retrieveNotes`
   - `summary`: MG-220 `compressContext` for the task's role, with the focus window set to the scope bars
   - `score_motifs`
   - `constraints`: the task constraints
   - `tools` and `toolSetVersion`

   A SHA-256 hash is taken over the compact text. The minimization check reuses `promptMinimizationViolation`. `recordTaskContext(store, ids, task, ctx, at)` appends a `task.context` event that holds metadata only.
3. **MCP bridge** (`include/midigenesis/mcp/role_tools.h`, `src/mcp/role_tools.cpp`, mg_mcp). It provides the following parts:
   - `inAppRegistry()`: the built-in tools plus the song-workspace tools.
   - `classifyTool`: classifies each tool from its side effect and capabilities. A tool is refused when its input requires `session_id` or `project_id`.
   - `providerToolName`: maps tool names to provider-safe names (dots become underscores).
   - `strictProjection`: projects each input schema to the strict subset that the provider accepts.
   - `validateRoleToolSets`: checks the sets for existence, class agreement, uniqueness and the 20/24/16 limits, using `ai::checkProviderSchema`.
   - `buildRoleClientTools(registry, role, songWorkspace, run)`: builds `ai::ClientTool`s for one role. Their handlers call `registry.call` with a `ToolContext` bound to the song workspace. A successful propose call is recorded as a `StagedProposal`. After every call, the main head token is compared with its value at start.

## Technical Context

**Language/Version**: C++20 MSVC /W4 /WX.
**Dependencies**:
- mg_core: orchestration context compression (MG-220), the session views (MG-359/360), ai toolloop and structured (MG-174), and the workspace service (MG-322).
- mg_mcp: the tool registry (MG-183), the song workspace tools (MG-331) and the schema validator.

**Testing**:
- `tests/unit/test_role_context.cpp` (QtTest, core) covers:
  - exact notes compared against an independent filter
  - locks kept
  - budget refusal
  - determinism
  - minimization (a path-like title is not leaked)
  - the record event holds metadata only
  - each role's tool-set data
- `tests/unit/test_mcp_role_tools.cpp` (QtTest, links mg_mcp, through the existing `test_mcp_` prefix rule) covers:
  - validating all 20 roles
  - injected bad entries
  - projection limits
  - no id or path fields in offered schemas
  - a tool loop with `ScriptedModelProvider` that reads, then proposes a changed score: main is unchanged, there is 1 staged proposal, and the candidate is on a draft branch
  - a call to a tool that was not offered is refused
  - a critic role is not offered the propose tool
- `tests/core_standalone/role_tools_check.cpp` (Qt-free, links mg_mcp, registered as `core.role_tools`) covers validation of all sets and one context build.

**Constraints**:
- Mocks only, with no real provider.
- No new tool is added to the registry.
- The MCP stdio server and its catalog are unchanged.

## Constitution Check

- II (offline core): the context builder lives in mg_core; the bridge lives in mg_mcp, which links only mg_core; no network. **Pass.**
- III (safe optional integrations): no shell, file, network, code or export tools are offered; changes are staged only. **Pass.**
- VII (privacy): the context is minimized, and the record event stores hashes and names, never text. **Pass.**
- V (test-first): a red phase comes first. **Planned.**

The post-design re-check also passes.

## Project Structure

```text
include/midigenesis/orchestration/role_tools.h, src/orchestration/role_tools.cpp
include/midigenesis/orchestration/role_context.h, src/orchestration/role_context.cpp
include/midigenesis/mcp/role_tools.h, src/mcp/role_tools.cpp
tests/unit/test_role_context.cpp, tests/unit/test_mcp_role_tools.cpp
tests/core_standalone/role_tools_check.cpp (+ tests/CMakeLists.txt: core.role_tools)
docs/round3/research/mg-361-role-context.md; docs/research/sources.json + source-register.md (S580..S586)
```

## Complexity Tracking

| Choice | Why | Simpler alternative rejected |
|---|---|---|
| Tool data in mg_core, admission rules in mg_mcp | mg_core cannot link mg_mcp, but sessions and records need the tool names | Put everything in mg_mcp: the core context record could no longer name the tools |
