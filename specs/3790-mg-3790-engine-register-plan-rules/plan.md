# Implementation Plan: A register is checked before the song is compiled, and a plan is written from a checked song spec

**Branch**: `feat/g-engines-5` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

The engine stage of validation explains a refusal with the engine's measured limits. Six new prompt entries (spec and plan from spec: system,
user, repair) join the catalogue. One new module reads and checks a song spec, builds the prompts and checks a plan against its spec.
`midigenesis mgl spec` offers this offline.

## Technical Context

**Language/Version**: C++20, no Qt

**Primary Dependencies**: none new; `engine_limits`, `lint`, `checkPlan` and the prompt catalogue exist

**Storage**: none

**Testing**: CTest `backlog.r8_332.ac04_register_refused_before_compile`, `backlog.r8_332.ac05`, `cli.mgl_spec_*`; the existing prompt, lint and engine tests

**Target Platform**: Windows x64 first; Linux and macOS as they are

**Project Type**: core library and command line

**Performance Goals**: a check in under one second (only the spec's engines are measured)

**Constraints**: every prompt in use and every seeded output byte-identical; nothing is sent

**Scale/Scope**: one core file pair, six prompts, one command

## Constitution Check

| Rule | Result |
|---|---|
| Qt-free core | Pass |
| Offline, no spending | Pass: prompts are printed, never sent |
| Old output unchanged | Pass: new catalogue ids only; an advice text of validation gets longer |
| No imitation, no copied music | Pass: both prompts forbid it, the checks refuse links, paths and code |
| Honest reports | Pass: limits are measured or "not measured" |

Checked again after the design below: no change.

## Project Structure

### Documentation (this feature)

`spec.md`, `plan.md`, `research.md`, `data-model.md`, `quickstart.md`, `contracts/song-spec.md`, `checklists/`, `tasks.md`

### Source Code (repository root)

```text
src/mgl/compiler.cpp                                   the advice of a refused engine
src/orchestration/prompt_kit.cpp                       prompts song.spec.* and plan.from_spec.* v1
include/midigenesis/orchestration/song_spec.h, src/orchestration/song_spec.cpp   read, check, prompts, plan against spec
src/cli/mgl_cli.cpp                                    `mgl spec`
tests/core_standalone/song_spec_check.cpp, tests/fixtures/mgl/spec/   test and planted files
docs/mgl/README.md
```

**Structure Decision**: one new core file pair; the rest extends existing files.

## Complexity Tracking

None.
