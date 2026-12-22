# Implementation Plan: The studio keeps a complete Claude Code reply (MG-4067)

**Branch**: `fix/recheck-studio-1` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`ClaudeCodeCliProvider::send` (src/qt/claude_cli_provider.cpp) keeps the parsed reply when the run was ended by the idle
or wall limit after a complete, successful result line: the response is ok, and the cell record gets
`reply_kept: complete_after_end` beside its `run_end`. On Cancel after a complete result it returns the cancel failure and
keeps the text for the route (`reply_kept: unused_after_cancel`). It keeps the raw stream of every started run. The studio
route (`CliStudioRoute::send`, src/qt/cli_studio_route.cpp) writes a kept reply into the call's reply file and, for a send
without a usable reply, the raw stream into `replies/call-N.stream.jsonl`, named `stream_path` in the call record; this
is one small function of its own (another slot works in the same file, MG-3929).

## Technical Context

**Language/Version**: C++20, Qt 6 (src/qt is the Qt adapter layer; mg_core untouched)
**Testing**: QtTest in mg_qt_tests (`tests/qt/qt/test_claude_cli_mg4067_reply_kept.cpp`, picked up by the `^test_claude_cli`
rule that passes the fake claude and fixtures), the fake claude `hang` mode with `success.jsonl` and `truncated.jsonl`
**Constraints**: never the real program; one start per send; no resend; provider folder local only

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| Qt-free core | no change under src/core..export | PASS |
| Offline default / no silent resend | nothing is sent again; the kept reply after Cancel is not used | PASS |
| CLI exception conditions (isolation flags, auth mode, no credential reading) | unchanged | PASS |
| Honest records | the record says how the reply was kept and how the run ended | PASS |

## Project Structure

- src/qt/claude_cli_provider.cpp, include/midigenesis/qt/claude_cli.h (provider: keep reply, raw stream, record field)
- src/qt/cli_studio_route.cpp, include/midigenesis/qt/cli_studio_route.h (route: save kept reply and stream; `streamPath`)
- tests/qt/qt/test_claude_cli_mg4067_reply_kept.cpp; tests/qt/CMakeLists.txt (ledger test names)
- tests/qt/test_claude_cli_studio_route.cpp: unchanged (its cancel case still reports not ok)
