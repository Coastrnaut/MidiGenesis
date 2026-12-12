# Implementation Plan: real_validation CLI caps and usage ledger (MG-1217)

**Branch**: `feat/mg-1215-1219-rv-cli` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

## Summary

`parseBackend` reads `--usage-file`, `--usage-start` and `--cell-time-cap` into `CliBackend` and refuses a start at or
above 85. A `cliUsageGate(wire)` check runs before every CLI cell (in `CliCellGuard::send` and `runCliLoopCell`): it
reads the reading, and on a stop or an unreadable reading halts the wire, writes a `usage_stop` wire event and returns a
`LimitExceeded` failure before any process starts. After each started cell `appendCliUsage(...)` writes one
`mg.rv.cli_usage/1` row (API-price estimate from `claudePrice`, never booked). Cell records gain `caps`; loops get the
output cap through `CLAUDE_CODE_MAX_OUTPUT_TOKENS`; the time cap replaces the timeout for CLI processes; the dry plan
shows the caps and usage options.

## Technical Context

**Language/Version**: C++20 | **Dependencies**: MG-1215 CLI section, group A provider (output cap), group B runner
(`extraEnv`, `wallClockMs`) | **Storage**: `<out>/cli-usage.jsonl` | **Testing**: tests/qt/test_real_validation_cli.cpp |
**Constraints**: fail closed on readings; spend files untouched | **Scale**: ~150 lines

## Constitution Check

| Principle | Status |
|---|---|
| III Safe integrations (limits, no unauthorized spend) | Pass: usage stop fails closed; nothing booked |
| VI Honest quality | Pass: estimates labelled `estimate: subscription` |
| VII Privacy | Pass: usage rows hold counts only |

## Project Structure

```text
tests/tools/real_validation.cpp
tests/qt/test_real_validation_cli.cpp
```
