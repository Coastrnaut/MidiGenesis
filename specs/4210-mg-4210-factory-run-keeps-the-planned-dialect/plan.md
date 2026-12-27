# Implementation Plan: A planned run reads its songs in the dialect it was planned with (MG-4210)

**Branch**: `feat/mg-4210-planned-dialect` (cut from `feat/mg-4199-rest`) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4210-mg-4210-factory-run-keeps-the-planned-dialect/spec.md`

## Summary

`--dialect` is written into `run.json` when a new folder is planned. Every later command compares the value it was given with the one in the plan
and refuses another one. The runner takes the dialect of the plan, so the joining, the check of the joined song and the run's summary file all
use it. A cut that is held because no dialect is known says so.

## Technical Context

**Language/Version**: C++20 (MSVC, presets windows-msvc-ninja)

**Primary Dependencies**: none new; mg_core only

**Storage**: `run.json` gets the optional field `dialect`; no other file changes

**Testing**: core.factory_run (plan, run, refusal, note), cli.factory_cli_route (the real commands with the stand-in for Claude Code)

**Target Platform**: Windows x64 is of record; Linux and macOS build the same code

**Project Type**: CLI and core library

**Performance Goals**: none; one comparison of two words for each command

**Constraints**: plans without the option keep every byte; request text unchanged; Qt-free core

**Scale/Scope**: 4 source files, 2 test files, the command guide

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- I, native toolchains and Qt-free core: all changes are in the core and its command line. PASS
- II and III, offline by default, safe integrations: no new connection, no resend. A wrong dialect is refused before anything is sent. PASS
- V, proportionate and honest verification: today's silent hold is the planted fault; no provider is contacted. PASS
- VI, no unsupported claims: the note says only that no dialect was given. PASS
- VII, privacy: the note keeps the text around the cut that it shows today, nothing more. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4210-mg-4210-factory-run-keeps-the-planned-dialect/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/dialect.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/factory.h          the planned dialect as an option of a run and of planning
src/ai/factory/factory_run.cpp            write, compare, refuse, and use the planned dialect in the runner
src/ai/factory/factory_join.cpp           the words of the held cut (one line)
src/cli/factory_batch_cli.cpp             pass `--dialect` on, also for a detached start; print it in `factory plan`
docs/cli/README.md                        the four rules
tests/core_standalone/factory_run_check.cpp, tests/cli/factory/test_factory_cli_route.cpp
```

**Structure Decision**: the comparison lives where the plan's other settings are compared. So the command line, the studio and a detached start get
the same rule.

## Complexity Tracking

None.
