# Implementation Plan: Hear two versions at the same loudness

**Branch**: `feat/b1000-io-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

A core function takes two rendered sounds, measures them with the product's BS.1770-5 measurement on 16-bit samples, turns the
louder one down and measures again. `midigenesis render A --ab B` renders both versions, calls it and writes two files.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new (the existing loudness and audio code)

**Storage**: two WAV files

**Testing**: CTest `cli.render.ab_loudness_match` (written, not run); the test measures the written files itself and has material on
which average level and integrated loudness disagree

**Target Platform**: all

**Project Type**: desktop application with a command line

**Performance Goals**: at most four measurements per side; rendering dominates

**Constraints**: plain render byte-identical; Qt-free core; the studio panel is owned by another work item

**Scale/Scope**: one function, three options of one command

## Constitution Check

- I: core code only. Pass.
- II: same input gives the same files. Pass.
- III: measurement, matching and command are separate; nothing is added to the player. Pass.
- IV: no MIDI data changes. Pass.
- V: the test plants a case that an average-level match would fail. Running it is left to the final test run. Pass.
- VI (honest results): the shown values are measured on the samples that are written; a pair that misses 0.5 LU is refused. Pass.
- VII: no new data. Pass.

Re-checked after design: no violation.

## Project Structure

```text
include/midigenesis/export/ab_loudness.h, src/export/ab_loudness.cpp   # matchAbLoudness, renderAbPair
src/cli/main.cpp                                                       # render --ab, --out-b, --match-loudness
tests/core_standalone/render_ab_loudness_check.cpp                     # measures the files the program wrote
tests/cmake/render_ab_loudness.cmake, tests/generators/CMakeLists.txt  # driver and registration
docs/cli/README.md
```

**Structure Decision**: beside the A/B audition code in the export module.

## Complexity Tracking

No violation.
