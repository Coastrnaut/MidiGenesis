# Implementation Plan: MG-184 MCP stdio transport

**Branch**: `worktree-agent-a5acff6114b76b712` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add the transport-independent server core `mg::mcp::McpServer` (`server.h/.cpp`: one line in, at most one response line out,
dual-era dispatch per `docs/mcp/protocol.md`, tools/list and tools/call over the MG-183 registry, log sink) and the executable
`midigenesis_mcp` (`src/mcp/main.cpp`: binary-mode stdin/stdout, bounded line reader with 1 MiB overflow handling, flush per
message, logs to stderr, exit on EOF or closed stdout). Prove interoperability and stdout purity with three recorded sessions run
against the built executable by a CMake-script CTest (all presets), plus an in-process QtTest suite. Upgrade the compatibility
matrix rows with process-level evidence and add an implemented T05 mitigation (malformed/oversized input bounded).

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_mcp` (protocol, registry), `mg_core`; CRT `_setmode`/`_fileno` for binary stdio on Windows

**Storage**: none

**Testing**: `tests/unit/test_mcp_server.cpp` (QtTest, in-process); CTests `mcp.stdio_legacy`, `mcp.stdio_modern`,
`mcp.stdio_noise` (CMake script `tests/cmake/mcp_stdio_test.cmake` over `tests/fixtures/mcp/interop/*.in.jsonl` with golden
`*.expected.jsonl`), `mcp.stdio_usage` (unknown flag → exit 2, empty stdout); MG-184 step in `tests/core_standalone/mcp_check.cpp`

**Target Platform**: Windows x64 Debug/Release/core-only

**Project Type**: library + executable

**Performance Goals**: fixture sessions complete in < 1 s; 60 s hard timeout in tests

**Constraints**: stdout = protocol only; no sockets/process/shell in `src/mcp` (threat_check); no Qt; deterministic output for
golden files (no timestamps or random ids in MG-184 responses)

**Scale/Scope**: 1 header, 2 sources, 1 CMake script, 3+3 fixture files, 1 QtTest, CMake wiring, docs and threat update

## Constitution Check

I PASS. II offline, no network PASS. III separate tool-service process per ADR 0005, core-only link PASS. IV n/a. V test-first PASS.
VI matrix keeps real-app rows untested and labelled PASS. VII no external code PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/mcp/server.h        # NEW: McpServer, ServerOptions, LogLevel, serverVersion
src/mcp/server.cpp                      # NEW
src/mcp/main.cpp                        # NEW: midigenesis_mcp stdio loop
src/CMakeLists.txt                      # add_executable(midigenesis_mcp src/mcp/main.cpp) linking mg_mcp
tests/cmake/mcp_stdio_test.cmake        # NEW: process-level purity + golden check
tests/fixtures/mcp/interop/{legacy_2025-11-25,modern_2026-07-28,noise}.{in,expected}.jsonl  # NEW
tests/unit/test_mcp_server.cpp          # NEW
tests/core_standalone/mcp_check.cpp     # + MG-184 step
tests/CMakeLists.txt                    # mcp.stdio_* tests
docs/mcp/protocol.md                    # matrix: process-level rows; running the server
docs/security/threat-register.json      # T05: implemented mitigation for bounded malformed input
```

## Research citations

MG-182 P2 (dual-era server behaviour), P3 (message rules, codes), P4 (discover), P5 (stdio framing, stdout purity, stderr logs,
EOF exit), P6/P8 (tools), P7 (legacy lifecycle), P10 (Desktop logs stderr per server).

## Gate

Interoperability fixtures and stdout purity (`mcp.stdio_*`), `test_mcp_server`, `core.mcp_standalone`; Debug/Release/core gates.

## Complexity Tracking

No violations.
