# Implementation Plan: A failed output names what stays

**Branch**: `feat/mg-4802-paid-answers-kept` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4834-mg-4834-failed-output-names-what-stays/spec.md`

## Summary

One shared function writes several output files in order and, when one fails, names the files written, replaced and not written. `studio song create` and `studio chart calibrate` use it. Both check all places first with the existing check. `song create` adds the draft, the version and the next command to the error.

## Technical Context

**Language/Version**: C++20, Qt-free

**Primary Dependencies**: the existing output check and atomic writer of the studio commands

**Storage**: none new

**Testing**: checks on songs in memory and files in a fresh folder; the calibration as a real process

**Target Platform**: Windows x64 of record; Linux and macOS development builds

**Project Type**: command line over a Qt-free core

**Performance Goals**: none

**Constraints**: codes, exit codes, file bytes and requests unchanged

**Scale/Scope**: three source files, four test files

## Constitution Check

- I Native toolchains: standard C++. Pass.
- II Local-first, offline, deterministic core: no connection; no Qt. Pass.
- V Proportionate, honest verification: one test per story, planted faults. Pass.

Re-checked after the design: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/4834-mg-4834-failed-output-names-what-stays/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/texts.md
└── tasks.md
```

### Source Code (repository root)

```text
src/cli/studio/studio_core.h, studio_core.cpp   # several files in order, with the names on a failure
src/cli/studio/studio_song.cpp                  # places first; the stored song in the error
src/cli/studio/studio_chart.cpp                 # places first; one call for the three files
tests/cli/studio/song/failed_output_check.cpp   # new
tests/cli/studio/song/song_flow_check.cpp, paid_answer_check.cpp   # a later failure made another way
tests/cli/chart_calibrate.cmake                 # a refused place replaces nothing
```

**Structure Decision**: existing files and one new test file.

## Complexity Tracking

None.
