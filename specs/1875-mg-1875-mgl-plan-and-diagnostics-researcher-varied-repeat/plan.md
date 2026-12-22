# Implementation Plan: Varied-repeat planting with a stated varied fraction (MG-1875)

**Branch**: `feat/r7-g049-mgl` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

New `plantVariedRepeat(input, VariedRepeatRequest{songId, variedFraction, seed})` in the one planting library
(src/analysis/transform_suite_varied.cpp, declared in include/midigenesis/analysis/transform_suite.h). It calls
`plantCopy` with transform `section_transplant` (level 1) at the request seed, finds the copied notes of pitched tracks
in the output (the label's `changes.added_notes`, matched by track, start, duration, pitch and velocity), picks
V = round(f x N) of them with a seeded partial Fisher-Yates over `RandomStream(seed).substream("varied")` (one rng call
per statement), moves each by +2 semitones (-2 when above 125), and rewrites the label: transform `varied_repeat`,
params {varied_fraction, repeat_notes, varied_notes, achieved_fraction}, `changes.varied_notes` [{before, after}],
`changes.added_notes` after the edit, `output_sha256` again. The existing name lists are untouched.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (analysis, core); no Qt, no network
**Storage**: none
**Testing**: core.r6_varied_repeat_levels (tests/r6/metamorphic/levels/varied_repeat_check.cpp, mg_core_tests program)
**Target Platform**: Windows x64 primary; Linux/macOS dev
**Project Type**: library
**Performance Goals**: n/a
**Constraints**: Qt-free core; deterministic; the frozen seven-transform, copy and construct sets unchanged
**Scale/Scope**: about 120 lines plus one test program

## Constitution Check

- mg_core stays Qt-free and network-free. PASS
- Planted labels from construction only; no metric value in a label. PASS
- Historical planted sets and hashes unchanged (new entry point, no list change). PASS

## Project Structure

```text
include/midigenesis/analysis/transform_suite.h        VariedRepeatRequest, plantVariedRepeat, kVariedRepeatVersion
src/analysis/transform_suite_varied.cpp               the planter
src/analysis/CMakeLists.txt (or the mg_core source list) one line
tests/r6/metamorphic/levels/varied_repeat_check.cpp   independent recount at 0, 0.25, 0.5, 1; planted label defect
tests/core/CMakeLists.txt                             registration
```

## Complexity Tracking

None.
