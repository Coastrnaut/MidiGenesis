# Implementation Plan: Tool bridge MCP server (MG-1210)

**Branch**: `feat/mg-1210-1214-cli-bridge` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

## Summary

A pure line handler (`McpBridgeServer`) answers the MCP stdio subset and forwards tool calls through a `BridgeLink`
interface; the production link is a local socket (named pipe on Windows, Unix socket elsewhere) to the parent's bridge
host (MG-1211). `runToolBridge(pipeName)` wires stdin/stdout to the handler; a test program `cli_bridge_server` and,
later, `mg_real_run tool-bridge` (MG-1215) call it.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `mg::Json` (core); Qt 6 Core + Network (QLocalSocket only; no TCP, no HTTP) in the transport

**Storage**: none

**Testing**: `tests/qt/test_cli_bridge_server.cpp` (QtTest, mg_qt_tests); in-process handler tests over a fake link and an
end-to-end test that starts `mg_qt_tests cli_bridge_server --pipe NAME` against a local test host

**Target Platform**: Windows x64 (record), Linux, macOS

**Project Type**: test-tree tool library (`mg_cli_bridge`, beside `mg_real_validation`; never linked into mg_core)

**Performance Goals**: a forwarded call adds under 50 ms on the local pipe

**Constraints**: no file, process or network access; 1 MiB line bound; 120 s per-call wait; no retry

**Scale/Scope**: about 400 lines of code, one test program

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: C++/CMake, Qt local sockets on all three platforms |
| II Offline core | Pass: lives in tests/tools; mg_core untouched; local pipe only, no outbound connection |
| III Safe optional integrations | Pass: exposes only the parent's tools; refuses everything else |
| V Test-first | Pass: handler tests before transport code |
| VI Honest quality | Pass: tests use a scripted client, never a real CLI; nothing claims a real run |
| VII Privacy | Pass: no logging of tool inputs; no file reads (owner Q6) |

Post-design: unchanged.

## Project Structure

```text
tests/tools/cli_bridge/bridge_protocol.h      # pipe message shapes and bounds (shared with MG-1211/1212/1213)
tests/tools/cli_bridge/bridge_server.h/.cpp   # McpBridgeServer, BridgeLink, LocalSocketLink, runToolBridge
tests/tools/cli_bridge/bridge_server_main.cpp # test program cli_bridge_server (mg_qt_tests)
tests/qt/cli_bridge.cmake                     # mg_cli_bridge library + programs + test links (included from tests/qt/CMakeLists.txt)
tests/qt/test_cli_bridge_server.cpp
```

**Structure Decision**: tests/tools/cli_bridge as in the gap analysis (group B files), disjoint from group A
(src/qt/claude_cli*, provider factory) and group C (real_validation.*).

## Complexity Tracking

None.
