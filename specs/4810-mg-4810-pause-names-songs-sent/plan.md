# Implementation Plan: A factory pause names the songs already sent

**Branch**: `feat/mg-4802-paid-answers-kept` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4810-mg-4810-pause-names-songs-sent/spec.md`

## Summary

The runner counts the songs whose request left. When it halts between two songs, one function replaces "nothing was sent" in the halt's message by the sentence with that number. The command that sends several batches in turn passes its count on.

## Technical Context

**Language/Version**: C++20, standard library

**Primary Dependencies**: the factory runner (`runFactory`) and `runInterleave`

**Storage**: the batch's `status.json` and event list, as today; no new field

**Testing**: one check program that starts the real command line program with the stand-in for Claude Code

**Target Platform**: Windows x64 of record; Linux and macOS development builds

**Project Type**: command line program and desktop program over one core

**Performance Goals**: none

**Constraints**: requests, reason codes, exit codes and the moment of a halt unchanged; small edits, because MG-4562 changes the same file

**Scale/Scope**: three source files, one test file

## Constitution Check

- I Native toolchains: standard C++. Pass.
- II Local-first, offline, deterministic core: no connection, no Qt. Pass.
- V Proportionate, honest verification: one test over the real program, planted faults. Pass.

Re-checked after the design: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/4810-mg-4810-pause-names-songs-sent/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/texts.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/factory.h        # withSongsSent, songsSentBefore, songsSent
src/ai/factory/factory_run.cpp          # count, halt between two songs, wait for the reset
src/ai/factory/factory_interleave.cpp   # the count across batches
tests/cli/factory/test_factory_songs_sent_before.cpp
tests/cli/CMakeLists.txt
```

**Structure Decision**: existing source files, one new test.

## Complexity Tracking

None.
