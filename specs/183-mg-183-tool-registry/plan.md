# Implementation Plan: MG-183 Tool registry

**Branch**: `worktree-agent-a5acff6114b76b712` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add to `mg_mcp` a bounded JSON-Schema-subset validator (`schema_validator.h/.cpp`) and the tool registry (`tool_registry.h/
.cpp`): `ToolSpec` (name, title, description, version, input/output schema, capabilities, side-effect class, handler), a
`ToolRegistry` that refuses duplicates (also case-insensitive), bad names, unknown/forbidden capabilities, inconsistent side
effects and unbounded/unsupported schemas; argument validation before execution; output validation after; deterministic export
and MCP `tools/list` entries with derived annotations. Publish `docs/mcp/tool-registry.schema.json` (written in the supported
subset) and validate exports against it. Register two read-only MGL tools (`mgl.validate`, `mgl.format`) in
`builtinRegistry()`. Update threat T03's planned MG-183 mitigation to implemented with real test names.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: mg_core (`mg::Json`, `mg::Result`, MGL `parseAny`, `formatSource`, diagnostics), `std::regex`
(ECMAScript) for `pattern`; MG-182 protocol module

**Storage**: none (in-memory registry)

**Testing**: `tests/unit/test_mcp_registry.cpp` (QtTest): registry schema export check, duplicate and case-duplicate names, bad
names, capability set, forbidden tokens, side-effect consistency, schema subset refusals, ≥ 15 argument violations, output
validation, built-in tools end to end; MG-183 step in `tests/core_standalone/mcp_check.cpp`; fixture
`tests/fixtures/mcp/registry_cases.json` (invalid registrations and invalid arguments with expected issue paths — independent
oracle)

**Target Platform**: Windows x64 Debug/Release/core-only

**Project Type**: library

**Performance Goals**: validation linear in document size; registry build < 10 ms

**Constraints**: no Qt, no I/O, no sockets/process calls in src/mcp; bounded validation (depth 64 documents, 20 issues,
schema depth 16, 64 properties)

**Scale/Scope**: 2 headers, 2 sources, 1 schema doc, 1 fixture, 1 QtTest, mcp_check step, threat register update

## Constitution Check

I PASS. II offline, deterministic order PASS. III no new dependency (std::regex is the standard library) PASS. IV n/a. V
test-first with red log PASS. VI only tested claims; registry "no shell/file/network" proven by test PASS. VII no external code
PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/mcp/schema_validator.h  # NEW: SchemaRules, checkSchema, validate (issues with JSON pointers)
src/mcp/schema_validator.cpp                # NEW
include/midigenesis/mcp/tool_registry.h     # NEW: SideEffect, ToolSpec, ToolOutcome, ToolContext, ToolRegistry, builtinRegistry
src/mcp/tool_registry.cpp                   # NEW
src/mcp/mgl_tools.cpp                       # NEW: mgl.validate, mgl.format handlers + registration
docs/mcp/tool-registry.schema.json          # NEW: registry export schema (supported subset)
docs/mcp/protocol.md                        # + tools section (name rule, capability set, annotations)
tests/fixtures/mcp/registry_cases.json      # NEW: oracle cases
tests/unit/test_mcp_registry.cpp            # NEW
tests/core_standalone/mcp_check.cpp         # + MG-183 step
docs/security/threat-register.json, threat-model.md  # T03 MG-183 mitigation implemented
```

Migration: none.

## Research citations

P3 (JSON Schema usage: 2020-12 default dialect, no network `$ref`, bounded composition) and P6 (tool fields, name rule,
`outputSchema` conformance, annotations untrusted, validate inputs) from MG-182 research; S075/S076.

## Gate

Registry schema check (export validates against `docs/mcp/tool-registry.schema.json`) and duplicate-name checks in
`test_mcp_registry` and `core.mcp_standalone`; Debug/Release/core gates green; threat_check clean.

## Complexity Tracking

No violations.
