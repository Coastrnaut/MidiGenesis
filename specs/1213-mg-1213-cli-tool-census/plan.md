# Implementation Plan: CLI tool census (MG-1213)

**Branch**: `feat/mg-1210-1214-cli-bridge` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

## Summary

One pure function, `cliToolCensus(CensusInput) -> Json`, compares the API tool definitions with the bridge's tools/list
entries by per-tool digest, checks the CLI's session-start tool names against the bridge tools' CLI names, records the
tools used and the backend divergences, and sets `pass`. The test drives every role's real tool set through BridgeHost and
McpBridgeServer (in memory) to obtain the bridge listing the CLI would see.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (`Json`, `sha256Hex`, `ToolDefinition`), mg_cli_bridge
(MG-1210/1211) | **Storage**: none (the record is embedded in the cell record by MG-1215) | **Testing**:
tests/qt/test_cli_tool_census.cpp (QtTest; links mg_mcp for the in-app registry resolver) | **Target Platform**: Windows,
Linux, macOS | **Project Type**: test-tree tool library | **Constraints**: no provider request, no CLI process |
**Scale/Scope**: about 150 lines

## Constitution Check

| Principle | Status |
|---|---|
| II Offline core | Pass: no network, no process |
| III Safe integrations | Pass: the check proves no other tools are offered |
| VI Honest quality | Pass: census of fakes carries `mock: true`; nothing counts as a real run |
| VII Privacy | Pass: digests and names only, no transcript text |

## Project Structure

```text
tests/tools/cli_bridge/cli_tool_census.h/.cpp
tests/qt/test_cli_tool_census.cpp
tests/qt/cli_bridge.cmake        # adds the files and the test link (mg_mcp)
```

## Complexity Tracking

None.
