# Implementation Plan: MG-259 Interval descriptors

**Branch**: `worktree-agent-a294d65e9bdf6786d` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add the `interval` family (6 metrics) in Qt-free `src/analysis/metric_interval.cpp`, appended to the
registry after the pitch family. A shared `detail::melodyLineOf()` reproduces the baseline melody-line
policy without touching the frozen `analysis.cpp`. The longest non-overlapping repeat uses an O(n^2)
time / O(n) memory DP bounded to 4096 intervals. Tests: toy-melody QtTests with hand arithmetic,
non-redundancy fixtures against `melody.contour_variety` / `melody.leap_recovery`; the Python oracle
gains an interval section using a different repeat algorithm (binary search over lengths with hashing).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Python 3.10+ stdlib oracle

**Primary Dependencies**: mg_core only

**Storage**: none (docs regenerated)

**Testing**: QtTest `tests/unit/test_metric_interval.cpp`; `oracle.metric_families`; `core.metric_baseline`

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: reference song interval family < 100 ms Debug

**Constraints**: baseline unchanged; deterministic; no Qt in mg_core

**Scale/Scope**: 6 metrics; registry 45 -> 51

## Constitution Check

| Principle | Status |
|---|---|
| I, II, III | Pass (pure core functions, analysis module only) |
| V | Pass: red build recorded; independent oracle |
| VI | Pass: descriptors/conformance kinds, advisory targets, no taste claim |
| VII | Pass: gap-fill concept from music-theory literature (Meyer; von Hippel and Huron on post-skip reversal) formulated independently; no code copied |

Post-design re-check: pass.

## Project Structure

```text
src/analysis/metric_interval.cpp        # interval specs + computation, melodyLineOf, longestNonOverlappingRepeat
src/analysis/metric_families.h          # + intervalSpecs, computeIntervalMetrics, melodyLineOf, longestNonOverlappingRepeat
src/analysis/metric_registry.cpp        # append family
tests/unit/test_metric_interval.cpp     # toy melodies, non-redundancy, monophonic policy, unknowns
tests/unit/test_metric_pitch.cpp        # count assertion made family-relative (registry grows)
tests/oracles/metric_family_oracle.py   # + interval family
docs/metrics/*                          # regenerated + round2-families.md interval section
```

## Complexity Tracking

None.
