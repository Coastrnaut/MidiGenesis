# Implementation Plan: Factory auto-usage reader diagnostics (MG-3773)

**Branch**: `feat/g-factory-followups` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

The Qt-free reader module gains `maskUsageReport` (cut to 64 KiB, `[email]`, `[token]`) and an optional `raw_file`
in the usage-log line. `UsageReading` gains `failureNote`: a failed reading (never valid, time 0) that tells the
runner why. `checkUsage` adds that note to the `factory.usage_unknown` pause message. The studio route's `readUsage`
takes a machine-wide turn (a lock file in the temporary folder) around the report run, and, when asked to keep raw
reports, saves the masked text of an exit-0 report that cannot be read as `usage-raw-<at>.txt`. The factory reader
(midigenesis_ws) asks to keep raw reports, retries after 3, 30 and 60 seconds on `cli.usage.reader_failed` (`kUsageRetryWaitsMs`, amendment
2026-12-20; `MG_FACTORY_USAGE_RETRY_MS` replaces every wait in tests; each try is its own usage-log line), and returns the
failure note naming the saved file. The fake Claude Code gains `FAKE_CLAUDE_USAGE_ONCE` (a report for the first call
only).

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_ai (Qt-free), mg_qtsupport (QProcess, QLockFile), midigenesis_ws factory host
**Storage**: the usage-log folder (run folder, or the interleave `--out` folder)
**Testing**: `ai.cli_usage_reader` (masking, log entry), `cli.factory_auto_usage` (fake Claude Code: AC-1..AC-4),
`core.factory_run` (the note in the pause message)
**Target Platform**: Windows x64; Linux and macOS development builds
**Constraints**: Qt-free core; the studio's own readings keep no text (default off); never read stored credentials
**Scale/Scope**: cli_usage_reader.{h,cpp}, cli_send_guard.h, factory_run.cpp, cli_studio_route.{h,cpp}, factory_host.cpp,
fake_claude_cli.cpp, three tests, docs/cli README

## Constitution Check

- **II. Qt-free core**: masking and the log entry stay in mg_ai; the lock file and process stay in the Qt route. Pass.
- **III. Safe optional integrations**: no new outbound connection; only the report's standard output is read; masked
  and capped; no credentials read; no resend of a send (the retry repeats only the local usage report). Pass.
- **V. Proportionate verification**: planted reports through the fake only. Pass.

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/ai/cli_send_guard.h      # UsageReading::failureNote
include/midigenesis/ai/cli_usage_reader.h    # maskUsageReport, kUsageRawCapBytes, kUsageRetryWaitsMs, usageLogEntry(raw_file)
src/ai/cli_usage_reader.cpp
src/ai/factory/factory_run.cpp               # checkUsage names the note
include/midigenesis/qt/cli_studio_route.h    # setKeepRawUsageReport, lastUsageRawFile
src/qt/cli_studio_route.cpp                  # machine-wide turn; raw file
src/cli_ws/factory_host.cpp                  # retries on the schedule; failure note
tests/tools/fake_claude_cli.cpp              # FAKE_CLAUDE_USAGE_ONCE
tests/ai/cli_usage_reader_check.cpp, tests/cli/factory/test_factory_auto_usage.cpp, tests/core_standalone/factory_run_check.cpp
```
