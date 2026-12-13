# Implementation Plan: Loop a passage with one lead-in, and try it in another key

**Branch**: `feat/b1000-io-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The loop planner gains two pure functions: the list of passes, and a temporary transposed copy of the song. A small render helper
puts the passes end to end, and `midigenesis render --loop-bars` writes them to a file.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: one WAV file

**Testing**: CTest `core.loop_region.lead_in_first_pass_and_transpose` (written, not run) with hand-written ticks and pitches

**Target Platform**: all

**Project Type**: desktop application with a command line

**Performance Goals**: two region renders regardless of the number of passes

**Constraints**: the song object is read only; the existing loop plan and the plain render keep their results; the studio
controller is owned by another work item

**Scale/Scope**: two core functions, one render helper, five options of one command

## Constitution Check

- I: core code only. Pass.
- II: same input gives the same file. Pass.
- III: planning, copying and rendering are separate functions. Pass.
- IV: the copy stays within MIDI 0 to 127 or is refused. Pass.
- V: expected ticks and pitches are written by hand; running the test is left to the final test run. Pass.
- VI (honest results): the command prints the passes that the file holds. Pass.
- VII: no new data. Pass.

Re-checked after design: no violation.

## Project Structure

```text
include/midigenesis/core/loop_region.h, src/core/loop_region.cpp         # planLoopPasses, transposedAudition
include/midigenesis/export/loop_audition.h, src/export/loop_audition.cpp # renderLoopAudition
src/cli/main.cpp                                                         # render --loop-bars and its options
tests/core_standalone/loop_region_passes_check.cpp, tests/candidate_comparison.cmake
docs/cli/README.md
```

**Structure Decision**: extend the loop planner; the render helper stands beside the other audition code.

## Complexity Tracking

No violation.
