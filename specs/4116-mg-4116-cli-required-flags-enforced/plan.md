# Implementation Plan: Claude Code is not used when its help lacks a flag we need (MG-4116)

**Branch**: `feat/mg-4116-required-flags` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

MG-1205's flag check already reads Claude Code's help, but only its `--effort` answer is used. This feature keeps the
whole report with the program, refuses a call that would need a missing required flag (`cli.flags_missing`) in the
studio (when the send is prepared, and at Send) and the factory (after the program is found, before consent), adds a
last check where the command line is built, makes mg_real_run pass no optional flag without `--cli-help`, and compares
the fullest command line with the flag table in both directions.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), Qt 6 only outside mg_core
**Primary Dependencies**: none new
**Storage**: none (the report is kept in memory with the found program)
**Testing**: CTest; the planted stand-in `fake_claude_cli` (new `FAKE_CLAUDE_HELP=no_flag:<name>` mode); `claude` is never run
**Target Platform**: Windows x64 (runs of record), Linux and macOS dev
**Project Type**: desktop app plus command lines
**Performance Goals**: no new process starts (the help is read once, as today)
**Constraints**: mg_core stays Qt-free; offline default; no provider contacted by any check
**Scale/Scope**: about 8 files of product code, 4 test files

## Constitution Check

- Qt-free core: the refusal function and the builder's check live in src/ai/provider (mg_core); PASS.
- Offline default, consent, no silent fallback: a refusal starts nothing and switches to nothing; PASS.
- Mocks never count as real: the stand-in is used only in tests; PASS.
- Tooling in C++: no script added; PASS.

## Design

1. **Core (claude_cli.h, claude_cli_flags.cpp)**: `CliOptionalSupport` gains `helpRead` and `missingRequired` (table
   order). New `kCliToolOnlyFlags` (`--mcp-config`, `--allowedTools`) and
   `std::optional<ProviderFailure> cliFlagsRefusal(const CliOptionalSupport&, bool usesTools)`:
   no help read → `cli.flags_missing` "Claude Code's --help could not be read; nothing was sent"; else every missing
   required flag, minus the tool-only flags when the call uses no tools, named in table order.
   `cliOptionalSupport(report)` fills the two new fields.
2. **Builder (claude_cli_args.cpp)**: when `inv.support.helpRead`, any flag on the built line that is in
   `missingRequired` refuses with `cli.flags_missing` (FR-008). Without a help report nothing changes here.
3. **Studio (cli_studio_route.*)**: `probeHelp` keeps the report in `CliProgram` (`support.missingRequired`,
   `helpRead`). `prepare()` refuses with `cliFlagsRefusal(support, false)` after the connected check (before the
   preview, so before consent); `send()` checks again before the guard.
4. **Factory (factory_host.cpp)**: after `findProgram` and the version check, `cliFlagsRefusal(program.support,
   false)` refuses with `cli.flags_missing`, before consent and the first send.
5. **mg_real_run (tests/tools/real_validation.cpp)**: without `--cli-help`, `support.maxTurns` stays false and the
   source is "no help read" (FR-005); with it, the check is unchanged, and a tool cell is refused if a tool-only flag is
   missing.
6. **Tests**: core table comparison both ways with a planted removed row; builder refusal; studio prepare/send refusal
   with a stand-in lacking `--no-session-persistence` and with `FAKE_CLAUDE_HELP=fail`; factory refusal through
   `midigenesis_ws factory` with the stand-in; mg_real_run's planned line without `--cli-help`.

## Project Structure

```text
include/midigenesis/ai/claude_cli.h          CliOptionalSupport fields, cliFlagsRefusal, kCliToolOnlyFlags
src/ai/provider/claude_cli_flags.cpp          cliFlagsRefusal
src/ai/provider/claude_cli_args.cpp           cliOptionalSupport fills them; buildCliArgs last check
include/midigenesis/qt/cli_studio_route.h     (CliProgram keeps support as today)
src/qt/cli_studio_route.cpp                   probeHelp, prepare, send
src/cli_ws/factory_host.cpp                   refusal after findProgram
tests/tools/real_validation.cpp               no optional flag without --cli-help
tests/tools/fake_claude_cli.cpp               FAKE_CLAUDE_HELP=no_flag:<name>
tests/ai/claude_cli_flags_check.cpp (or the existing flag test)   table comparison, builder refusal
tests/qt/test_claude_cli_studio_route.cpp     studio refusals
tests/cli (factory test)                      factory refusal
```

## Complexity Tracking

None.
