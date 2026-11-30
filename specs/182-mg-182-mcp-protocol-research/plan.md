# Implementation Plan: MG-182 MCP protocol research

**Branch**: `worktree-agent-a5acff6114b76b712` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Record the verified MCP protocol facts (official pages, access date 2026-11-30) and pin a dual-era revision set
(`2026-07-28` modern, `2025-11-25` legacy) in one product constant. Add the Qt-free, network-free tool-service library
`mg_mcp` (`src/mcp`, `include/midigenesis/mcp`, toolservice layer of ADR 0005) with the protocol module: revision list, error
codes, JSON-RPC envelope classification and version selection (modern per-request `_meta`, legacy `initialize` negotiation).
Publish `docs/mcp/protocol.md` with the research record, the compatibility matrix and the Claude Desktop / Claude Code recipe.
Tests feed the official example message shapes to the version-selection logic; a test checks the documented revision list
equals the constant. The stdio server loop is MG-184.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: mg_core (`mg::Json` bounded parser/canonical serializer, `mg::Result`); no new third-party code

**Storage**: none

**Testing**: `tests/unit/test_mcp_protocol.cpp` (QtTest, Qt builds); `tests/core_standalone/mcp_check.cpp` (CTest
`core.mcp_standalone`, every preset incl. core-only); fixture `tests/fixtures/mcp/version_cases.json` (client message shapes
from the official examples with expected outcomes)

**Target Platform**: Windows x64 Debug/Release/core-only

**Project Type**: library (+ docs); executable arrives in MG-184

**Performance Goals**: n/a (pure functions, microseconds)

**Constraints**: no sockets/HTTP/process launches in `src/mcp` (threat_check surface policy); no Qt in `mg_mcp`; error codes
restricted to the clarified set; echoed requested version clipped to 64 bytes

**Scale/Scope**: 1 header + 1 source, 1 doc, 1 fixture, 2 test files, CMake wiring

## Constitution Check

I native CMake/MSVC PASS. II offline: research was done in development only; product has no network code PASS. III modular:
new toolservice library depends on core only, inside ADR 0005 rules PASS. IV n/a (no MIDI change). V test-first: red log
before implementation PASS. VI honest claims: matrix separates tested fixture rows from documented-only rows; no claim that
Claude Desktop/Code were run PASS. VII provenance: spec text paraphrased with URLs, no copying beyond short identifiers PASS.
Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/mcp/protocol.h      # NEW: revisions, error codes, envelope, version selection
src/mcp/protocol.cpp                    # NEW
src/CMakeLists.txt                      # NEW target mg_mcp (STATIC, links mg_core only)
docs/mcp/protocol.md                    # NEW: research record, compatibility matrix, Claude Desktop/Code recipe
tests/fixtures/mcp/version_cases.json   # NEW: official message shapes + expected outcomes
tests/unit/test_mcp_protocol.cpp        # NEW (QtTest; links mg_mcp)
tests/core_standalone/mcp_check.cpp     # NEW (Qt-free; CTest core.mcp_standalone)
tests/CMakeLists.txt                    # wiring
```

Migration: none (new module). Historical fixtures untouched.

## Research citations

S075 (MCP spec 2026-07-28), S076 (MCP security best practices), S077 (JSON-RPC 2.0) in `docs/research/sources.json`, re-verified
2026-11-30; details and exact facts in [research.md](research.md).

## Gate

Official protocol source + compatibility matrix with tested versions: `docs/mcp/protocol.md` rows marked tested name
`test_mcp_protocol` / `core.mcp_standalone`; native Debug/Release/core gates green.

## Complexity Tracking

No violations.
