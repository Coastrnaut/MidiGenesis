# Implementation Plan: One rule for a repeated option on every command line

**Branch**: `feat/w1-g023-studio-song-cli` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

One shared check, called on the command line before any command runs, refuses an option given twice unless the command
documents it as repeatable. It sits in the header the command lines already share (`src/cli/option_table.h`) and is
called at the four places where a command line is read: the shared table parser, the front door of `midigenesis` (which
covers the commands with their own small parsers: adherence, judge, listen, lifecycle, revisions, target, mgl, factory
post, envelope, review-stdio, experiment), the factory batch runner of both programs, and the studio parser, where the
repeatable options are the parameters whose catalogue type is a list.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: none

**Testing**: CTest `backlog.cap_0232.ac04_repeated_option_rule` (a CMake script driving the three programs), plus the CLI,
workspace CLI and studio suites as the touched areas

**Target Platform**: Windows x64 (record), Linux, macOS

**Project Type**: desktop application with command lines

**Performance Goals**: none (one pass over the words of a command line)

**Constraints**: usage exit code 2 from the shared exit table; Qt-free core; nothing runs before the check

**Scale/Scope**: `option_table.h`, `main.cpp`, `factory_batch_cli.cpp`, `factory_cli.cpp`, `ws_cli.cpp`, `studio_core.cpp`,
`studio_catalog.{h,cpp}`, `docs/cli/README.md`, one test script

## Constitution Check

- I (native toolchains, Qt-free core): the check is header-only standard C++ in a Qt-free header. Pass.
- II (offline, deterministic): no network; the refusal depends only on the words of the command line. Pass.
- III, IV (modules, MIDI correctness): no engine or MIDI change. Pass.
- V (proportionate verification): one acceptance test with refused and accepted cases in each program. Pass.
- VI (honest results): the out-of-scope tools are named in the spec. Pass.
- VII (privacy, provenance): the message names the option only, never a value (a value may be a key). Pass.

Re-checked after design: no violation.

## Project Structure

```text
src/cli/option_table.h            # repeatable set in OptionTable; firstRepeatedOption(); repeatedOptionMessage()
src/cli/main.cpp                  # front-door check for every midigenesis command (repeatable: factory record --file, factory parity groups)
src/cli/factory_cli.cpp           # record event: --file repeatable in its table
src/cli/factory_batch_cli.cpp     # factory batch runner: the check before its option loop
src/cli_ws/ws_cli.cpp             # library: --root repeatable; other subcommands through the table parser
src/cli/studio/studio_catalog.*   # repeatableOptions(row): list-typed parameters (+ compile-seed with compile_seeds)
src/cli/studio/studio_core.cpp    # refusal after the row is known, before anything opens
tests/cli/repeated_option_rule.cmake, tests/cli/CMakeLists.txt
docs/cli/README.md
```

## Complexity Tracking

No violation.
