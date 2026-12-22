# Implementation Plan: usage-reader-shared

**Branch**: `feat/usage-reader-shared` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free rules in `mg::ai` (include/midigenesis/ai/cli_usage_reader.h, src/ai/cli_usage_reader.cpp): the 300 s limit and
330 s lock wait constants, the heading-line rule for "figures missing", and the shared-reading file (write text, parse
with age, future, login and figure checks). `CliStudioRoute::readUsage` (src/qt/cli_studio_route.cpp) waits for the
turn, uses a valid shared reading (logging it as shared), else reads and, on success, writes the shared file through
QSaveFile. The fake gains a usage delay for slow-answer tests.

## Technical Context

C++20; mg_ai (Qt-free) for rules, mg_qt for the route; tests in tests/ai/cli_usage_reader_check.cpp (core) and
tests/qt/test_claude_cli_usage_reader.cpp (route, fake only), tests/tools/fake_claude_cli.cpp (FAKE_CLAUDE_USAGE_DELAY_MS).

## Constitution Check

- Qt-free core: the rules live in mg_ai with no Qt. PASS.
- Offline default, no credentials: the shared file holds figures, times and a sha256 of the settings-folder path only;
  the program is never the real Claude Code in tests (MG_NO_LIVE_CALLS and the fake). PASS.
- No silent send: an unknown reading still pauses (unchanged factory path; asserted). PASS.

## Project Structure

- include/midigenesis/ai/cli_usage_reader.h, src/ai/cli_usage_reader.cpp: constants, heading rule, shared-reading text.
- include/midigenesis/qt/cli_studio_route.h, src/qt/cli_studio_route.cpp: shared use and write, share-folder test seam.
- tests/tools/fake_claude_cli.cpp: FAKE_CLAUDE_USAGE_DELAY_MS.
- tests/fixtures/claude_cli/usage_headings_no_figures.txt: the recorded shape, rewritten.
- tests/ai/cli_usage_reader_check.cpp, tests/qt/test_claude_cli_usage_reader.cpp, tests/cli/factory/test_factory_auto_usage.cpp.
