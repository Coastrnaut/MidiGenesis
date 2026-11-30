# Implementation Plan: MG-197 MCP resources and prompts

**Branch**: `worktree-agent-a6be11ea8ebfa5468` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add a `ResourceCatalog`/prompt module to `mg_mcp` (`include/midigenesis/mcp/resources.h`, `src/mcp/resources.cpp`) that serves
versioned static resources (MGL guide from `mgl::modelReference()`, MGL schema from `mgl::mglSchemaText()`, engine catalog from
`gen::GeneratorRegistry::builtin()`, original composer workflow text), a project-summary template over opaque session/project ids,
and three original prompts with escaped, delimited arguments. `McpServer::dispatch` gains `resources/list`,
`resources/templates/list`, `resources/read`, `prompts/list`, `prompts/get` (both eras; modern adds caching hints), announces the
capabilities in discover/initialize, and refuses subscription/completion methods. A `guide.read` tool mirrors the static resources
for tools-only hosts. Permissions (MG-196) apply to reads.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_mcp` (server, registry, workspace, permissions), `mg_core` (`mgl::modelReference`,
`mgl::mglSchemaText`, `gen::GeneratorRegistry`, `trackRoleName` or equivalent)

**Storage**: none

**Testing**: `tests/unit/test_mcp_resources.cpp` (QtTest), MG-197 step in `tests/core_standalone/mcp_check.cpp`, CTest
`mcp.stdio_resources` (new golden session), refreshed `mcp.stdio_legacy`/`mcp.stdio_modern` goldens, `test_mcp_server` regressions

**Target Platform**: Windows x64 Debug/Release/core-only

**Constraints**: no Qt, no I/O, no paths; error codes within the six-code policy; ASCII fixed texts; bounded outputs

**Scale/Scope**: 2 new sources, server/main edits, 1 QtTest, 1 golden session, docs, threat register

## Constitution Check

I PASS. II offline, deterministic content (pinned library texts) PASS. III toolservice only PASS. IV read-only material; locks
untouched PASS. V test-first PASS. VI no claims PASS. VII original texts only, no copied material PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/mcp/resources.h     # NEW: staticResources(), readResource(), promptList(), getPrompt(), registerGuideTools()
src/mcp/resources.cpp                   # NEW
include/midigenesis/mcp/server.h        # (no API change)
src/mcp/server.cpp                      # capabilities, dispatch of resources/* and prompts/*, caching hints, refusals
src/mcp/tool_registry.cpp               # registers guide.read
tests/unit/test_mcp_resources.cpp       # NEW
tests/core_standalone/mcp_check.cpp     # MG-197 step
tests/fixtures/mcp/interop/resources_2026-07-28.{in,expected}.jsonl  # NEW golden session
tests/fixtures/mcp/interop/{legacy,modern}*.expected.jsonl           # capabilities + guide.read + legacy resources/list
tests/CMakeLists.txt                    # mcp.stdio_resources
docs/mcp/protocol.md                    # resources/prompts section, matrix rows, error-code note
docs/security/threat-register.json      # T06 prompt-injection boundary mitigation
```

## Migration

Behaviour changes on purpose: discover/initialize capabilities gain `resources` and `prompts`; the legacy golden's `resources/list`
request (previously `-32601`) now returns the resource list; `tools/list` gains `guide.read`. Existing tool entries stay
byte-identical.

## Fixtures and oracles

Library texts (modelReference, schema text, registry list) as oracles for reads; project summary versus the session's compiled
score; injection corpus (closing markers, fake system text, control characters, 1001-char goal); version-case oracle for both eras.

## Negative tests

Unknown URI, `file:///C:/x`, `https://...`, `midigenesis://guide/../x`, uppercase/percent-encoded ids, other-session ids, closed
session, cursor values, unknown prompt, missing/unknown/oversized/control-character arguments, subscribe/listen/completion methods,
permission-denied reads (session restricted without score.read).

## Research citations

research.md R1..R5 (official MCP pages for 2026-07-28 and 2025-11-25, accessed 2026-11-30); MG-163 model reference and schema;
MG-196 permissions.

## Gate

Host capability detection and prompt injection boundaries: `test_mcp_resources::capabilitiesAnnouncedInBothEras`,
`test_mcp_resources::promptInjectionStaysInsideDataBlocks`, `test_mcp_resources::resourcesEqualLibrary`,
`mcp.stdio_resources`, `mcp.stdio_legacy`, `mcp.stdio_modern`, `core.mcp_standalone`; Debug/Release; Release + core-only CTest.

## Complexity Tracking

No violations.
