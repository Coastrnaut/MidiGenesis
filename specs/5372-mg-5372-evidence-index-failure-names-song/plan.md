# Implementation Plan: A song that can't be entered in the index ends the run and is named

**Branch**: `feat/mg-5371-5375` | **Date**: 2026-12-30 | **Spec**: [spec.md](spec.md)

## Summary

`mg_evidence run` appends the index rows with the checked append of the platform layer and, when that fails, ends through the technical failure that it already has. `real_validation` writes the song files first and
the rows after them, in one checked append, and its record failure can name a song. It takes its run folder by making it.

## Technical Context

**Language/Version**: C++20; Qt 6 Core in `real_validation` only

**Primary Dependencies**: `mg::platform::appendDurable` (MG-1079), the record failures of MG-1134, the technical failure of MG-951

**Storage**: `songs/index.csv` and the song files of a run; no new file and no new format

**Testing**: the runner harness of MG-3154 with a planted analysis; the Qt record tests of MG-1134 with the mock provider and the planted write faults

**Target Platform**: Windows x64, Linux x64, macOS arm64

**Project Type**: command-line tools

**Performance Goals**: one flushed append for each kept song

**Constraints**: every byte of a run without a failure stays the same; the old Python runner stays the comparison; no request to a provider

**Scale/Scope**: two source files

## Constitution Check

- Qt stays out of the core and of `mg_evidence`: the append is in `mg_core`. Pass.
- Proportionate, honest verification: a failure is said and never counted as a finished run. Pass.
- Local first: only mock providers in the tests. Pass.
- After the design: the same.

## Project Structure

```text
tools/evidence/run_steps.cpp                keepSong: checked copy, checked rows, the technical failure
tests/tools/real_validation.h/.cpp          SongKeeper: files first, checked rows, the song in the message; the run folder in one step
tests/r6/r7/run_harness.cpp                 case index_failure
tests/evidence/CMakeLists.txt               registration
tests/qt/fs/fsc_records.cpp                 slots indexFailureNamesSong, sameSecondFolders
tests/qt/CMakeLists.txt                     registration
```

## Order

Tests with their registration first, then `mg_evidence`, then `real_validation`.

## Complexity Tracking

None.
