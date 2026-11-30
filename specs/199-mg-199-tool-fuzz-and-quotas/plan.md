# Implementation Plan: MG-199 Tool fuzz and quotas

**Branch**: `worktree-agent-aaa4b5b3f3248b5cd` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add a quota module to `mg_mcp` (`include/midigenesis/mcp/quotas.h`, `src/mcp/quotas.cpp`): `QuotaPolicy` (argument byte bound,
server and session token buckets, session call total) and `QuotaTracker` (pure bookkeeping driven by a caller-supplied monotonic
time). `McpServer::toolsCall` checks the argument size and both buckets after the permission decision and before argument
validation; refusals are `isError` tool results with `mcp.quota.*` codes and audit decision `throttled`. `ServerOptions` gains
`quotas` and an injectable `clock`. A read-only tool `workspace.quota` reports the policy and the remaining calls/tokens of a
session. `ToolRegistry::call` prefixes its own errors with typed codes (`mcp.tool.invalid_arguments`, `mcp.tool.internal_error`,
`mcp.tool.timeout`, `mcp.tool.bad_output`). A header-only fuzz harness (`tests/support/mcp_fuzz.h`) derives argument sets from
input schemas and is used by `test_mcp_fuzz` (QtTest, 48 per tool) and the Qt-free core check (8 per tool). An adversarial JSON
fixture is replayed through the server. Docs: bounds table in `docs/mcp/protocol.md`; threat register T05 planned item replaced.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_mcp` (server, registry, schema validator, workspace, permissions), `mg_core` JSON

**Storage**: none (quota state in memory, per server process)

**Testing**: `tests/unit/test_mcp_fuzz.cpp`, `tests/unit/test_mcp_quotas.cpp` (QtTest), MG-199 step in
`tests/core_standalone/mcp_check.cpp`, fixture `tests/fixtures/mcp/fuzz/adversarial.jsonl`, refreshed `mcp.stdio_legacy` golden

**Target Platform**: Windows x64 Debug/Release/core-only

**Constraints**: no Qt/network in mg_mcp; deterministic (seeded) fuzzing; bounded test time (< 60 s Release)

**Scale/Scope**: 1 header + 1 source, server/registry edits, 1 tool, 2 QtTests, 1 fixture, docs, threat register

## Constitution Check

I PASS. II offline/deterministic (seeded fuzz, injectable clock) PASS. III toolservice only PASS. IV no score change; locks
untouched PASS. V test-first (red log) PASS. VI only proven bounds claimed PASS. VII original fixtures PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/mcp/quotas.h        # NEW: QuotaPolicy, QuotaDecision, QuotaTracker, registerQuotaTools
src/mcp/quotas.cpp                      # NEW
include/midigenesis/mcp/server.h        # ServerOptions::quotas, ::clock; McpServer::quotas()
include/midigenesis/mcp/tool_registry.h # ToolContext::quotas, ::sessionClock (for workspace.quota)
src/mcp/server.cpp                      # quota checks in toolsCall
src/mcp/tool_registry.cpp               # typed registry error codes; registerQuotaTools in builtinRegistry
tests/support/mcp_fuzz.h                # NEW schema-derived argument generator
tests/unit/test_mcp_fuzz.cpp            # NEW
tests/unit/test_mcp_quotas.cpp          # NEW
tests/core_standalone/mcp_check.cpp     # MG-199 step
tests/fixtures/mcp/fuzz/adversarial.jsonl  # NEW
tests/fixtures/mcp/interop/*.expected.jsonl # refreshed (typed invalid-arguments text, workspace.quota in tools/list)
docs/mcp/protocol.md                    # bounds and quotas section
docs/security/threat-register.json, threat-model.md  # T05 mitigation implemented (threat_check --write)
```

## Migration

Behaviour changes on purpose: registry error texts gain a code prefix (goldens refreshed); `tools/list` gains `workspace.quota`;
calls beyond the default quotas are refused (defaults far above interactive use). Existing tool results are unchanged.

## Fixtures and oracles

Schema-derived oracles: every valid result validated against its output schema by the registry; typed-error regex
`^mcp\.[a-z_]+(\.[a-z_]+)+: `; reply size <= 256 KiB + envelope; adversarial fixture lines with expected error code or
result class; deterministic clock for quota arithmetic (burst, refill, totals computed by hand).

## Negative tests

Wrong types, out-of-range numbers, oversized strings (maxLength + 1), missing required, extra properties, deep nesting (40
levels), huge arrays, unknown ids, control characters, lone surrogate escapes, duplicate keys, 600 KiB argument, expired budget.

## Research citations

research.md R1 (MCP tools page: servers rate limit and validate inputs, S075), R2 (JSON-RPC errors, S077), R3 (token bucket),
R4 (fuzzing methodology, S069 as mapped in the register).

## Gate

Adversarial JSON and timeout fixtures: `test_mcp_fuzz::*`, `test_mcp_quotas::*`, `core.mcp_standalone`, `mcp.stdio_legacy`,
`mcp.stdio_modern`, `mcp.stdio_noise`; Debug/Release; Release + core-only CTest; threat check clean.

## Complexity Tracking

No violations.
