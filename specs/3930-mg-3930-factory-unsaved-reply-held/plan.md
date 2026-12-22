# Implementation Plan: A paid reply that could not be saved is never a finished song (MG-3930)

**Branch**: `feat/factory-cli-continued` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3930-mg-3930-factory-unsaved-reply-held/spec.md`

## Summary

The runner collects each file that it could not store, with its text, writes that list into the attempt's record, holds the cell and
stops the run (FR-001 to FR-006). The Claude Code call writes its output to `stream.jsonl` while it arrives and gives the runner the
output from memory (FR-004, FR-008). A callback from the call writes the continuation line to `events.log` (FR-009). The studio already
refuses missing or changed texts through MG-3912; its message is tested here (FR-007).

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: Qt 6 Core only in the Claude Code call (src/qt); the runner is Qt-free

**Storage**: the run folder; the attempt's `record.json` gets the list `unsaved` only when a save failed

**Testing**: CTest `core.factory_run` (mock route, planted folders in place of files), `cli.factory_cli_route` (stand-in program), the
Qt test of the call

**Target Platform**: Windows x64; Linux and macOS build the same code

**Project Type**: desktop application with command-line programs

**Performance Goals**: a line is in the file within 1 second (SC-005); the call loop looks every 50 ms

**Constraints**: the request, arguments and environment of the call do not change (FR-010); no live call in tests (FR-012)

**Scale/Scope**: output up to 64 MiB for each call, as today

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | Pass: standard C++20 and the existing file seams |
| II Local-first, deterministic core | Pass: the runner stays Qt-free; no new input |
| III Safe optional integrations | Pass: never an automatic resend (FR-006); the call itself does not change (FR-010) |
| IV MIDI correctness | Pass: a part of a song is not taken for the song |
| V Proportionate verification | Pass: planted failed saves with the mock route and the stand-in; a planted build must fail |
| VI Honest claims | Pass: a held song says what was lost |
| VII Privacy | Pass: the text goes only into the attempt's record, beside where `reply.txt` lies; never into `events.log` |

Checked again after the design below: no change.

## Project Structure

### Documentation (this feature)

```text
specs/3930-mg-3930-factory-unsaved-reply-held/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/unsaved-reply.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/factory.h             # SendOutcome: stream not stored; RouteSender: the continuation callback
src/ai/factory/factory_run.cpp               # the list of unsaved files, the held cell, the stop, the events line
include/midigenesis/qt/claude_cli.h          # the call's continuation callback; the provider gives its last output
src/qt/claude_cli.cpp                        # writes the output while it arrives
src/qt/claude_cli_provider.cpp               # keeps the last output
src/qt/factory_cli_route.cpp                 # reads the facts from memory
docs/cli/README.md
tests/core_standalone/factory_run_check.cpp
tests/cli/factory/test_factory_cli_route.cpp
tests/qt/test_claude_cli_invoker.cpp
tests/tools/fake_claude_cli.cpp              # existing pause before the second reply is used
```

**Structure Decision**: extend the existing files; no new source file.

## Complexity Tracking

No violations.
