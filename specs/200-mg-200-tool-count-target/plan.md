# Implementation Plan: MG-200 Tool count target

**Branch**: `worktree-agent-aaa4b5b3f3248b5cd` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `include/midigenesis/mcp/catalog.h` / `src/mcp/catalog.cpp` to `mg_mcp`: `toolCatalog(const ToolRegistry&)` builds a JSON
catalog (tool rows, alias pairs, variants, distinct operations, strategy counts obtained by calling the discovery tools
`engines.search` (all pages), `evolve.operators`, `arrangement.templates` and `metrics.catalog` through the registry as a client
would, target result) and `toolCatalogMarkdown(const Json&)` renders `docs/mcp/tool-catalog.md`. `midigenesis_mcp --print-catalog`
prints the Markdown. CTest `mcp.tool_catalog_current` compares the printed text with the committed document; QtTest
`test_mcp_catalog` checks counts, alias/variant detection (including a synthetic alias), distinct strategy ids and the target; the
Qt-free core check gets an MG-200 step. No tool is added.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_mcp` registry and discovery tools; `mg_core` JSON

**Storage**: none

**Testing**: `tests/unit/test_mcp_catalog.cpp`, CTest `mcp.tool_catalog_current` (`tests/cmake/mcp_catalog_test.cmake`), MG-200
step in `tests/core_standalone/mcp_check.cpp`

**Target Platform**: Windows x64 Debug/Release/core-only

**Constraints**: deterministic output (sorted names, fixed text); ASCII; no Qt/I/O in the catalog module

**Scale/Scope**: 1 header + 1 source, main option, 1 QtTest, 1 CTest script, 1 generated doc

## Constitution Check

I PASS. II deterministic, offline PASS. III toolservice only PASS. IV no score change PASS. V test-first (red log) PASS. VI honest
counts: tool contracts and strategies reported separately, aliases gated, metrics not counted PASS. VII PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/mcp/catalog.h       # NEW: toolCatalog, toolCatalogMarkdown, kToolTarget = 100
src/mcp/catalog.cpp                     # NEW
src/mcp/main.cpp                        # --print-catalog
tests/unit/test_mcp_catalog.cpp         # NEW
tests/cmake/mcp_catalog_test.cmake      # NEW (compare printed catalog with the doc)
tests/CMakeLists.txt                    # mcp.tool_catalog_current
tests/core_standalone/mcp_check.cpp     # MG-200 step
docs/mcp/tool-catalog.md                # NEW generated
docs/mcp/protocol.md                    # link and counting rule
```

## Migration

None; new option and doc only.

## Fixtures and oracles

Registry size; hand-written expected variant list (the five role-scoped generator tools over `generator.run`); synthetic alias
registry (copy of `score.summary` under another name) must be reported; engines.search ids paged to the end compared with
`total`; `test_mcp_generators::everyStrategyReachable` proves callability per strategy.

## Negative tests

Synthetic alias -> target not met; synthetic variant detected; stale doc -> CTest fails (cmake script compares bytes).

## Research citations

research.md R1 (counting rule), R2 (alias/variant definitions), MCP tools page (S075): tools are listed by `tools/list` with
distinct names and schemas.

## Gate

Count distinct tool contracts separately from strategy count; no aliases or schema inflation: `test_mcp_catalog::*`,
`mcp.tool_catalog_current`, `core.mcp_standalone`, `test_mcp_generators::everyStrategyReachable`.

## Complexity Tracking

No violations.
