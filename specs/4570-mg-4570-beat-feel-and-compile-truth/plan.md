# Implementation Plan: beat-feel --regions and mgl compile tell the truth

**Branch**: `feat/small-s1-music-language` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

`beat-feel` counts by comparing the stored notes with the input. `mgl compile` gets one place through which every end without a file passes.

## Technical Context

**Language**: C++20 | **Storage**: none | **Testing**: CTest, in the gate | **Constraints**: notes, files and exit codes stay

## Constitution Check

Command line only; `mg_core` untouched, no Qt, no network: passes. No risk area (decision 494).

## Files

```text
src/cli/main.cpp                     cmdBeatFeel: counts after the notes are put back
src/cli/mgl_cli.cpp                  cmdCompile: the sentence; writeTogether: says itself what happened
tests/cli/beat_feel.cmake            parts 5 and 6: regions, locked bars
tests/cli/mgl_compile_no_file.cmake  new: cli.mgl_compile_no_file
tests/cli/CMakeLists.txt, docs/mgl/README.md
```

## Design

After both steps the command has three starts for each note: input, after delay and swing, after the regions. Put back → unchanged, and one less
in the region that moved it. Otherwise a start that differs from the input is `delayed` if the delay step lists it, else `swung`.
`locked_kept` adds each region's `lockedLeft`. A region with nothing left says `not done (its notes would have moved into locked bars)`.

`cmdCompile` becomes a wrapper: a result other than 0 prints the sentence, unless the write step itself failed. No data model, no contract.
