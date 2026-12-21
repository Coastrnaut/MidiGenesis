# Implementation Plan: Voice-leading details for polyphonic parts, intended parallels and part distance

**Branch**: `feat/g-critique-4` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

One new core unit builds a details report beside the existing ones. It runs the version 2 definitions reading, which already splits a
polyphonic part into lines, moves intended power-chord parallels to their own list, lists every part pair with crossings and distance,
and judges the metric leading-tone findings by the mode at their bar. `studio theory check` prints it only with `--details`.

## Technical Context

**Language/Version**: C++20, MSVC, CMake presets

**Primary Dependencies**: none new

**Storage**: none

**Testing**: CTest `core.voice_details`, `core.voice_no_change`, `core.voice_chord_labels`, `cli.studio_theory_details`,
`cli.studio_theory_commands`

**Performance Goals**: at most twice the time of the check without details

**Constraints**: output without `--details` stays byte-identical; metric values, versions and the frozen definitions stay

**Scale/Scope**: 1 new core file pair, 2 options, 5 tests

## Constitution Check

- I Native toolchains: C++20 and CMake; no Qt in the core. Pass.
- II Local, offline, deterministic core: same song, same report. Pass.
- III Modular engines: uses the existing separation, checker and metric helpers; no copy of a formula. Pass.
- V Proportionate, honest verification: planted songs with known answers; not available instead of 0. Pass.
- VI No unsupported claims: observations, not verdicts on quality. Pass.
- After the design: unchanged, pass.

## Project Structure

```text
include/midigenesis/theory/voice_details.h, src/analysis/voice_details.cpp   the report, its style and its JSON
src/cli/studio/studio_theory.cpp, src/cli/studio/studio_core.cpp             --details, --style
tests/r6/theory/voice/voice_details_check.cpp                               planted songs, no change, chord names
tests/r6/theory/cli/theory_details_cli.cmake, theory_commands_cli.cmake      the options; one case per command
docs/cli/README.md
```

**Structure Decision**: the unit sits beside the metric findings because it reads the same private metric helpers.
