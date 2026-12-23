# Implementation Plan: A send without any output is named (MG-4200)

**Branch**: to be cut from `feat/mg-4182-one-reading` after its publication | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4200-mg-4200-send-without-output-is-named/spec.md`

## Summary

The part that reads the program's output already looks every 50 ms. It gets a second duty: 5 minutes after the start without a byte in the
answer stream it tells the runner once, and once more when the first byte comes. The runner prints a line and writes an entry to
`events.log`. `factory status` reads these entries and shows the message while the last one says "no output". Nothing is written yet.

## Technical Context

**Language/Version**: C++20 (MSVC, presets windows-msvc-ninja)

**Primary Dependencies**: Qt Core for the process route; mg_core for the runner, the events and the status; no new library

**Storage**: `events.log` in the run folder gets two new kinds of entry; no other file changes

**Testing**: cli.factory_cli_route and qt tests with the stand-in for Claude Code; core.factory_run and the watch check for the status

**Target Platform**: Windows x64 is of record; Linux and macOS build the same code

**Project Type**: CLI and core library

**Performance Goals**: one comparison of two times for each look at the output

**Constraints**: request and arguments unchanged; no stop, no resend, no new state; Qt-free core

**Scale/Scope**: about 5 source files, 3 test files, the command reference

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- I, native toolchains and Qt-free core: the process route stays in the Qt part; the core only gets a callback and reads events. PASS
- II and III, offline by default, safe integrations: no new connection, no resend, no silent change of route. PASS
- V, proportionate and honest verification: the stand-in that writes nothing is the planted fault; no test waits for minutes. PASS
- VI, no unsupported claims: the message says what is known (no output, how long) and that the request may have gone out. PASS
- VII, privacy: no prompt, song text or login folder in the message or the event. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4200-mg-4200-send-without-output-is-named/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/messages.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/qt/claude_cli.h, src/qt/claude_cli.cpp     the call after 5 minutes without output and at the first output
include/midigenesis/ai/factory.h                               the callback of a sender, the fields of a cell's state
src/qt/factory_cli_route.cpp                                   passes the callback on
src/ai/factory/factory_run.cpp                                 the printed lines, the events, the message in `factory status`
src/ai/factory/factory_watch.cpp                               the entry shows by itself; the stall rule must not count it as progress
docs/cli/README.md                                             the message and what a person can do
tests/cli/factory/test_factory_cli_route.cpp, tests/qt/, tests/core_standalone/
```

**Structure Decision**: the runner is the only one who knows whether output came, so it writes the fact and every reader uses its entries.

## Complexity Tracking

None.
