# Implementation Plan: Automatic usage reader for the Claude Code route

**Branch**: `feat/mg-3660-factory-route` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free part parses Claude Code's usage report into the MG-3588 guard's reading and builds the reader's fixed
arguments and its log entry. The studio's Claude Code route runs the report command (after the API-key preflight, with the
route's child environment and a 90-second limit), keeps only the figures, appends one log line per attempt, and the send
preview takes a reading by itself at Send when it has no fresh one.

## Technical Context

**Language/Version**: C++20; Qt 6 only in src/qt and src/gui
**Primary Dependencies**: MG-3588 send guard (UsageReading, readingFresh), MG-1206/1209 environment and API-key rules
**Storage**: `<studio data folder>/usage-log.jsonl` (append-only, durable append)
**Testing**: core check program `cli_usage_reader_check`; Qt test `test_claude_cli_usage_reader` with the fake claude
**Constraints**: Qt-free core; never the bare mode; no credential file read; report text never stored
**Scale/Scope**: one reading at most every 5 minutes

## Constitution Check

- Offline default and consent: the reader runs only after a person's Send or a run they started. PASS.
- Credentials: never read; API-key variables refuse before start (names only). PASS.
- Qt-free core: parser and arguments in mg_core. PASS.
- Tests with mocks only (the fake claude). PASS.

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/ai/cli_usage_reader.h   # args, parse, due, log entry, constants
src/ai/cli_usage_reader.cpp
include/midigenesis/qt/cli_studio_route.h   # readUsage(delivered), usageLogFile()
src/qt/cli_studio_route.cpp
src/gui/cli_send_preview.cpp                # automatic reading at Send when none is fresh
tests/tools/fake_claude_cli.cpp             # FAKE_CLAUDE_MODE=usage
tests/ai/cli_usage_reader_check.cpp         # core check (registered in tests/core/CMakeLists.txt)
tests/qt/test_claude_cli_usage_reader.cpp   # route + preview with the fake
tests/fixtures/claude_cli/usage_*.txt       # planted reports
```

## Complexity Tracking

None.
