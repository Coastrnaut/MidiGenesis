# Implementation Plan: Usage reader never sends a prompt (MG-3908)

**Branch**: `feat/usage-reader-no-send` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Make the usage reader start Claude Code with exactly `-p /usage`, classify output that has no weekly line into a
suspected model reply or a broken report, mark a suspected reply as a possible send in the usage log, and stop the
factory reader from retrying it. Planted fake-claude tests only.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets) | **Primary Dependencies**: mg_ai (Qt-free) for the parser and log
line; Qt 6 QProcess in `src/qt/cli_studio_route.cpp` | **Storage**: `usage-log.jsonl` lines (`mg.cli_usage_reading/1`)
| **Testing**: CTest `core.cli_usage_reader`, `core.live_call_guard`, `qt.claude_cli_usage_reader`, `cli.factory_auto_usage`,
`gui.cli_send_preview` | **Target Platform**: Windows x64 of record; Linux/macOS unchanged code paths | **Constraints**:
no live claude, no network, mg_core stays Qt-free; do not touch `cli_send_guard.*`, `factory_run.cpp` or the 79% labels (MG-3907)

## Constitution Check

- I Native toolchains: C++/CMake only. PASS.
- II Local-first, offline: the reader stays a local child process; the fix removes a hidden outbound send. PASS.
- III Safe optional integrations: API-key refusal, never `--bare`, no credential reads unchanged; no silent resend. PASS.
- V Proportionate verification: planted fake only; targeted tests. PASS.
- VII Privacy: the kept report text stays masked (MG-3773); no report text in the log. PASS.

Re-check after design: PASS (no new dependency, no new schema version; new log fields `auth_mode`, `possible_send`,
`at_utc` and `exit_code`).

## Design

1. `src/ai/cli_usage_reader.cpp`: `usageReportArgs()` returns `{"-p", "/usage"}`. `parseUsageReport` returns
   `cli.usage.reader_model_reply_suspected` when no "Current week (all models):" line exists, the text has a non-space
   character and no usage label line (research.md R1); else as now. `usageLogEntry` adds `auth_mode` on every line and
   `possible_send: true` for the new code. Header comments updated.
2. `src/qt/cli_studio_route.cpp`: keeps the raw masked text for the new code too (already: any parse failure), and
   (FR-009, research) passes the exit code to the log line; `usageLogEntry` writes `at_utc` and `exit_code` on every
   line. A usage read is never a cell, attempt or send (asserted in tests/cli/factory/test_factory_auto_usage.cpp).
3. `src/cli_ws/factory_host.cpp`: the retry loop already retries only `cli.usage.reader_failed`; add the plain pause note
   for the new code, and pass `FAKE_CLAUDE_COUNT` to the planted fake.
4. `tests/tools/fake_claude_cli.cpp`: `FAKE_CLAUDE_COUNT` file gets one appended line per start (args joined).
5. Tests and fixtures: new `usage_model_reply.txt`, `usage_week_only.txt`; `usage_malformed.txt` gains a `Usage`
   heading so it stays a broken report; reader, factory and live-guard tests updated (contracts/usage-reader.md).
6. Docs: `docs/cli/README.md` reader paragraph; header comments in `cli_studio_route.h`, `cli_usage_reader.h`.

## Project Structure

```text
specs/3908-mg-3908-usage-reader-no-send/  spec.md plan.md research.md data-model.md quickstart.md contracts/ tasks.md
src/ai/cli_usage_reader.cpp  include/midigenesis/ai/cli_usage_reader.h
src/cli_ws/factory_host.cpp  include/midigenesis/qt/cli_studio_route.h
tests/ai/cli_usage_reader_check.cpp  tests/qt/test_claude_cli_usage_reader.cpp  tests/cli/factory/test_factory_auto_usage.cpp
tests/tools/fake_claude_cli.cpp  tests/fixtures/claude_cli/usage_*.txt  docs/cli/README.md
```

## Complexity Tracking

None.
