# Implementation Plan: Claude Code is not used when its help lacks a flag we need (MG-4116)

**Branch**: `feat/mg-4116-required-flags` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

MG-1205's flag check reads Claude Code's help, but only its `--effort` answer was used. This feature keeps the whole report
with the program file it came from and refuses, with `cli.flags_missing`, a call that would need a flag the report does not
confirm. One function asks the program (`CliStudioRoute::confirmProgram`), one builds the factory's refusals on it
(`factoryProgramRefusal`), and every place that starts Claude Code goes through them: a single studio send (prepare and
Send), and the factory from the command line, the Run page and the Ask view, before anything is sent (FR-002) and again before every song.
Two last looks stand behind them: the command-line builder refuses a call without a report, and the start refuses a report
of another program file. mg_real_run passes no optional flag that its recorded help does not list.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), Qt 6 only outside mg_core
**Primary Dependencies**: none new
**Storage**: the last help read in full, one file per program SHA-256 and version, in the folder `midigenesis-claude-help` of the system's temporary folder; the report itself is kept in memory with the program
**Testing**: CTest; the planted stand-in `fake_claude_cli` (`FAKE_CLAUDE_HELP` modes `no_flag:<name>`, `fail_once:<file>` and `hang`); `claude` is never run
**Target Platform**: Windows x64 (runs of record), Linux and macOS dev
**Project Type**: desktop app plus command lines
**Performance Goals**: the help is read once per program file; before a song or a send only the file's SHA-256 is needed, which is kept per path, size and time (a launcher script also answers `--version`)
**Constraints**: mg_core stays Qt-free; offline default; no provider contacted by any check
**Scale/Scope**: about 14 files of product code, 2 of the test tool, 7 test files

## Constitution Check

- Qt-free core: the refusal function and the builder's check live in src/ai/provider (mg_core); PASS.
- Offline default, consent, no silent fallback: a refusal starts nothing and switches to nothing; PASS.
- Mocks never count as real: the stand-in is used only in tests; PASS.
- Tooling in C++: no script added; PASS.

## Design

1. **Core (claude_cli.h, claude_cli_flags.cpp, claude_cli_args.cpp)**: `CliOptionalSupport` holds `helpRead`,
   `helpProblem`, `missingRequired` (table order), `programSha256` (the file the help came from) and `helpNotAsked`.
   `cliFlagsRefusal(support, usesTools)` names every needed flag that is not confirmed; without a report that is every
   needed flag. `cliProgramChangedRefusal(usesTools)` is the same refusal for a report of another file.
2. **Builder (buildCliArgs)**: refuses a flag on the built line that the report marks missing, and a call without any
   report, unless `helpNotAsked` is set (FR-008).
3. **Asking the program (cli_studio_route.cpp, `confirmProgram`)**: gives a refusal or nothing and writes what it learned
   into the `CliProgram`. Order: the no-live-calls guard; the file's SHA-256 (`cli.binary_unreadable`); on a changed file, or
   for a launcher script each time, the version (`cli.version_unreadable`); on a changed file or version, or while no
   help has been read, the help (twice, then the stored help of the same SHA-256 and version); then `cliFlagsRefusal`.
4. **Studio send**: `setProgram` starts nothing. `prepare()` confirms after the connected check, before the preview and so
   before consent. `send()` confirms again and refuses `cli.version_changed` when the preview names another version.
5. **Factory (factory_cli_route.*)**: `factoryProgramRefusal(program, armVersion, effort)` is confirmProgram, then the arm's
   version (`factory.cli_version`), then its effort (`factory.cli_effort_unavailable`, MG-3915), then the flags.
   `makeCheckedFactoryCliRoute` is the only way the product makes a factory route (factory_host.cpp, studio_shell.cpp,
   factory_ask_view.cpp). The Ask view calls factoryProgramRefusal before it makes a plan. The route's sender calls it
   before every song; `factory_run.cpp` stops the run on its codes with `factory.claude_check` (FR-010).
6. **The start (claude_cli.cpp, runClaudeCli)**: a report whose `programSha256` is not the file's starts nothing.
7. **Settings panel**: "Find Claude Code" runs on another thread; the panel is off meanwhile (FR-011).
8. **mg_real_run**: without `--cli-help` the support says `helpNotAsked`, source "no help read". `CliRunnerOptions` has
   `listsMaxTurns` and `listsResume`, both false unless the recorded help lists the flag. Without `--max-turns` the runner
   ends its own child after the last turn's tool results; without `--resume` the final turn is refused.
9. **Tests**: see tasks.md. The list test (test_claude_cli_flags.cpp) searches src, include and tests/tools for program
   starts, senders and callers of the check, and compares the counts per file with a written list (FR-012).

## Project Structure

```text
include/midigenesis/ai/claude_cli.h               CliOptionalSupport, cliFlagsRefusal, cliProgramChangedRefusal
src/ai/provider/claude_cli_{flags,args}.cpp        the refusals; the builder's last look
include/midigenesis/qt/cli_studio_route.h          CliProgram, confirmProgram
src/qt/cli_studio_route.cpp                        confirmProgram, probeHelp, prepare, send
src/qt/claude_cli.cpp                              the start's last look
include/midigenesis/qt/factory_cli_route.h         factoryProgramRefusal, makeCheckedFactoryCliRoute
src/qt/factory_cli_route.cpp                       both, and the check before every song
src/ai/factory/factory_run.cpp                     factory.claude_check
src/cli_ws/factory_host.cpp                        the command line's caller
src/gui/studio_shell.cpp, src/gui/factory_ask_view.cpp   the Run page's and the Ask view's caller
src/gui/cli_route_settings_panel.{h,cpp}           the search beside the window
tests/tools/real_validation.cpp, tests/tools/cli_bridge/cli_tool_loop.{h,cpp}   mg_real_run
tests/tools/fake_claude_cli.cpp                    FAKE_CLAUDE_HELP modes
tests/gui/test_factory_claude_check.cpp            Run page, Ask view, settings panel
tests/cli/factory/test_factory_cli_route.cpp       a program replaced in the middle of a run
tests/cli/factory/test_factory_cli_effort.cpp      the command line's factory
tests/qt/test_claude_cli_{flags,studio_route}.cpp, test_cli_tool_loop.cpp, test_real_validation_cli.cpp
docs/cli/README.md                                 cli.flags_missing, factory.claude_check
```

## Complexity Tracking

None.
