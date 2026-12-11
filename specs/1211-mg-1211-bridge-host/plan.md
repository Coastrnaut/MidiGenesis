# Implementation Plan: Tool bridge host (MG-1211)

**Branch**: `feat/mg-1210-1214-cli-bridge` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

## Summary

`BridgeHost` is a pure message handler: `handle(Json) -> Json` over the cell's `ClientTool`s and the loop's
`ToolLoopOptions`, applying the API loop's per-call rules (schema check with the same message, invalid-input count,
clipping or byte bound, event notes, journal hooks) plus the whole-loop call cap and the stop rules. `BridgeHostServer`
wraps it in a `QLocalServer` on a unique name and is pumped by the runner (`poll(ms)`), serving one connection.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (`validateJsonSchema`, `ClientTool`, `ToolLoopOptions`,
`ToolLoopJournal`), Qt 6 Core + Network (QLocalServer only) | **Storage**: none | **Testing**:
tests/qt/test_cli_bridge_host.cpp (QtTest): side by side with `runToolLoop` over a scripted provider, using the real
MG-611 song tools of a `RoleToolSession` (locked BASS track) and synthetic tools for limits | **Target Platform**: Windows,
Linux, macOS | **Project Type**: test-tree tool library (mg_cli_bridge) | **Performance Goals**: negligible over the
handler | **Constraints**: no network; API loop code unchanged | **Scale/Scope**: about 300 lines

## Constitution Check

| Principle | Status |
|---|---|
| II Offline core | Pass: mg_core is only used, not changed; local socket only |
| III Safe integrations | Pass: same handlers and locks; proposals stay staged (handlers stage, never apply) |
| V Test-first | Pass: parity tests before host code |
| VI Honest quality | Pass: scripted providers and handlers only; no real model |
| VII Privacy | Pass: inputs are not logged; event notes are the API loop's notes |

## Project Structure

```text
tests/tools/cli_bridge/bridge_host.h/.cpp   # BridgeHost, BridgeHostServer
tests/qt/test_cli_bridge_host.cpp
tests/qt/cli_bridge.cmake                   # adds bridge_host.cpp and the test link
```

## Complexity Tracking

None.
