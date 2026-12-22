# Implementation Plan: MG-1951 MCP and role tools, system: create

**Branch**: `feat/r7-g133-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

src/mcp/protocol/server.cpp already has `cacheHints(result, modern, personal)` (ttlMs 3600000/0, cacheScope
public/private, modern revision only) for the resources and prompts results. server/discover and tools/list call it
too: discover with personal false; tools/list with a new scope rule, "private" (ttlMs still 3600000) when a song
workspace is bound, else "public". A Qt-free check drives McpServer on both revisions; its oracle runs on the real
replies and on a copy with the hints stripped (planted). The interop goldens are regenerated with
`cmake/goldens_update.cmake` CLASS=mcp; the diff is reviewed to hold only the new fields.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_mcp | **Testing**: CTest + interop goldens
**Constraints**: legacy replies byte-identical; tools.catalog.txt unchanged | **Scale/Scope**: 1 product file, 1 test

## Constitution Check

Qt-free mg_mcp, offline, no tool added: pass. Goldens: changed by their tool and named (Principle on fixtures). Post-design: pass.

## Project Structure

```text
src/mcp/protocol/server.cpp
tests/core_standalone/discovery_cache_hints_check.cpp, tests/mcp/CMakeLists.txt
tests/fixtures/mcp/interop/*.expected.jsonl (regenerated)
```

## Complexity Tracking

None.
