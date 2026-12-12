# Implementation Plan: CLI tool-loop runner (MG-1212)

**Branch**: `feat/mg-1210-1214-cli-bridge` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

## Summary

`runCliToolLoop(tools, opts, CliRunnerOptions, CliInvoker&) -> CliLoopOutcome {ToolLoopResult, record}` starts a
BridgeHost + BridgeHostServer (MG-1211), writes the MCP configuration into a fresh `QTemporaryDir` (system temp, outside
the repository), builds the argv, and runs the CLI through an interim `CliInvoker` whose run loop pumps the host server.
A minimal stream reader maps the stream-json lines to the loop result; the census (MG-1213) and the loop budget fields go
into the record. `makeCliToolLoopRunner(...)` adapts it to the `orch::ToolLoopRunner` seam. A test program
`cli_bridge_fake_claude` stands in for the CLI: it reads the MCP configuration, starts the real bridge, speaks MCP to it
and emits stream-json from a JSON script (`mock: true`).

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core, mg_cli_bridge, Qt 6 Core (QProcess, QTemporaryDir) |
**Storage**: temporary folder per loop, removed at the end | **Testing**: tests/qt/test_cli_tool_loop.cpp with the fake |
**Target Platform**: Windows, Linux, macOS | **Constraints**: never the real `claude`, never `--bare`, allow-listed child
env, kill only our own child | **Scale/Scope**: about 600 lines including the fake

## Constitution Check

| Principle | Status |
|---|---|
| II Offline core | Pass: mg_core unchanged; the runner lives in the test tree (mg_real_run links it in MG-1215) |
| III Safe integrations | Pass: tools via the bridge only; no resend; pinned model; announced switches are not in the runner |
| IV Privacy/credentials | Pass: allow-listed env, no credential file read, prompt hashed in the record |
| VI Honest quality | Pass: fake CLI only, `mock: true` |

## Project Structure

```text
tests/tools/cli_bridge/cli_tool_loop.h/.cpp     # runner, invoker seam, stream reader, records
tests/tools/cli_bridge/bridge_fake_cli.cpp      # cli_bridge_fake_claude test program
tests/qt/test_cli_tool_loop.cpp
tests/qt/cli_bridge.cmake
tests/fixtures/mg1212/*.json                     # fake session scripts (synthetic)
```

## Complexity Tracking

| Item | Why | Simpler alternative rejected |
|---|---|---|
| Interim invoker + stream reader | MG-1206/1207 (group A) are on another branch | waiting would idle the slot; the seam is small and replaced later |
