# Implementation Plan: Ctrl+C ends a song factory run without losing a paid answer

**Branch**: `feat/mg-4848-cli-loops-stop` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4848-mg-4848-ctrl-c-ends-cleanly/spec.md`

## Summary

A small stop key in the platform layer turns the first Ctrl+C into the stop request of MG-4852 (`RunControl::stop`), which the factory's
runner already looks at before each song. The second one, Ctrl+Break and the closing of the console set "end now"; the Claude Code runner
sees it, ends its process tree and reports the song as uncertain. The programs that a run starts no longer get the key themselves.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: standard library, Win32 console functions, POSIX signals; Qt 6 Core in the Claude Code runner only
**Storage**: the run folder's records, unchanged
**Testing**: CTest; one real-process test over the fake Claude Code program, one check of the runner
**Target Platform**: Windows x64 (primary), Linux x64 and macOS arm64
**Project Type**: command-line program
**Performance Goals**: the text within 1 s after the key; a wait ends within 5 s; the second key ends the run within 10 s
**Constraints**: mg_core stays free of Qt; no new network use; no automatic resend; output for programs unchanged
**Scale/Scope**: one new platform function pair, small changes in the runner, the factory command and three child starts

## Constitution Check

| Rule | Result |
|---|---|
| Core without Qt | pass: the key is in src/platform; Qt only where Claude Code is started |
| Platform seams instead of scattered `_WIN32` | pass: Windows and POSIX parts are in their platform files; the child start has one helper |
| Offline default, no silent resend | pass: nothing is sent that wasn't sent before; an ended song is uncertain and needs `factory rerun` |
| Mocks are never real models | pass: tests use the fake program, marked as mock |
| Tooling in C++ and CMake | pass |

After the design: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/4848-mg-4848-ctrl-c-ends-cleanly/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/stop-key.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/core/platform.h      StopKey
src/platform/platform.cpp                the shared part: what a press means
src/platform/platform_windows.cpp        console events
src/platform/platform_posix.cpp          SIGINT, SIGHUP
src/qt/stop_key_child.h                  a child that doesn't get the key
src/qt/claude_cli.cpp                    end now: ends the process tree, code cli.ended_now
src/qt/cli_studio_route.cpp              the usage and version questions: the same child start; end now ends them
src/ai/factory/factory_run.cpp           cli.ended_now is uncertain; the waits look at the stop
src/cli/factory_batch_cli.cpp            the key around run, rerun, interleave; the texts
src/cli_ws/factory_host.cpp              the wait between two usage tries; the fake's variable
tests/tools/fake_claude_cli.cpp          an answer that waits for a file
tests/cli/factory/test_factory_stop_key.cpp   real process, real key
tests/core_standalone/factory_ended_now_check.cpp   the class of an ended song, the waits
docs/cli/README.md                       how to stop a run
docs/architecture/threat-register.json   the new helper named in the list of places that touch process starts
```

**Structure Decision**: the existing folders; no new library.

## Complexity Tracking

None.
