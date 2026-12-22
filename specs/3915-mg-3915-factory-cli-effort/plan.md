# Implementation Plan: The factory passes the arm's effort to Claude Code, or refuses (MG-3915)

**Branch**: `integ/music-drop-3907` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The program finder also asks the CLI for `--help` (a local listing) and records whether `--effort` is offered and its
listed levels. The factory host refuses an arm effort the listing does not support (`factory.cli_effort_unavailable`)
before consent and any send. The command line already passes `--effort <level>` when support is set; the cell record
gains the field effort. `CLAUDE_CODE_EFFORT_LEVEL` is reserved, so extra variables cannot add it.

## Technical Context

**Language/Version**: C++20, MSVC (Windows x64 primary), CMake presets; Qt 6 only outside mg_core.
**Primary Dependencies**: Qt 6 Core (QProcess) in src/qt and src/cli_ws; Qt-free src/ai.
**Testing**: CTest `cli.factory_cli_effort` (mg_qt_tests runner) over `midigenesis_ws` and the fake Claude Code
(mg_core_tests `fake_claude_cli`); existing `cli.factory_*`, `test_claude_cli_*` suites.
**Target Platform**: Windows x64 (Linux/macOS builds unchanged in behaviour).
**Constraints**: no real Claude Code, no network, no credentials; mg_core never links Qt.

## Constitution Check

- Qt-free core: the level parser and the environment rule live in Qt-free src/ai; the process start stays in src/qt. PASS
- Offline default, no silent fallback: an unsupported effort refuses before any send; nothing switches. PASS
- CLI conditions (CLAUDE.md, owner 2026-12-13): isolation flags unchanged, never `--bare`, no credentials read; the help
  question sends no prompt and follows the live-call refusal. PASS
- Records: each cell records the CLI flags it ran with (argv hash) and now the effort. PASS

## Files

| File | Change |
|------|--------|
| include/midigenesis/ai/claude_cli.h, src/ai/provider/claude_cli_args.cpp | `CliOptionalSupport::effortLevels`, `cliEffortLevels()`, `CLAUDE_CODE_EFFORT_LEVEL` reserved in `buildCliEnvironment` |
| include/midigenesis/qt/cli_studio_route.h, src/qt/cli_studio_route.cpp | `CliProgram::helpRead`, `CliStudioRoute::probeHelp()`; `findProgram` calls it |
| src/cli_ws/factory_host.cpp | probe for the fake when the arm names an effort; the refusal |
| src/qt/claude_cli_provider.cpp | cell record field effort |
| tests/tools/fake_claude_cli.cpp | 2.1.355-style `--effort` help; `FAKE_CLAUDE_HELP` variants |
| tests/cli/factory/test_factory_cli_effort.cpp, tests/cli/CMakeLists.txt | `cli.factory_cli_effort` |

Max-turns behaviour is unchanged: `support.maxTurns` is not taken from the listing.

## Project Structure

Documentation in this folder: plan.md, research.md, data-model.md, contracts/effort-control.md, quickstart.md,
tasks.md (next step).
