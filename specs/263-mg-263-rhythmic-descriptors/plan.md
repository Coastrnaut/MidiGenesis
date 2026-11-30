# Implementation Plan: MG-263 Rhythmic descriptors

**Branch**: `worktree-agent-a698a932ba2dd3cbd` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add the `rhythm.ext` family (6 descriptors) in Qt-free `src/analysis/metric_rhythm.cpp`, appended after
`tension`. All notes (drums included, duration > 0) are mapped to a global sixteenth grid after optional
deswing; each grid slot gets its bar, slot-in-bar and metrical level from a per-meter hierarchy. Public
API: `RhythmSettings { double swing; }`, `rhythmSettingsFrom(c)` (metadata `analysis.swing`),
`computeRhythmDescriptors(c, settings)`, `metricLevel(num, den, slot)`, `interOnsetHistogram(c, settings)`.
`metric_tool dump` adds the composition metadata map. Baseline untouched.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Python 3 stdlib oracle

**Primary Dependencies**: mg_core (TimeMap meter map, barToTick, ppq)

**Storage**: none

**Testing**: QtTest `test_metric_rhythm`; `oracle.metric_families`; `core.metric_baseline`; `benchmark.round1_baseline`

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: O(notes log notes) plus pattern similarity O(256^2 x 64) worst case; reference song well under 1 s Debug

**Constraints**: baseline byte-identical; deterministic rounding floor(x + 0.5); swing 0.5 path exact integer arithmetic; no Qt; no copied code

**Scale/Scope**: 6 metrics; registry 68 -> 74

## Constitution Check

| Principle | Status |
|---|---|
| I, II, III | Pass |
| IV | Not affected (reads ticks only) |
| V Test-first | Pass: red build to `.autonomy/evidence/MG-263/red-phase-build.log`; oracle extension |
| VI Honest quality | Pass: descriptors only; syncopation not maximized (Witek 2014, S020, inverted U) and no groove claim |
| VII Provenance | Pass: Longuet-Higgins & Lee 1984 (S019) via secondary summaries, Fitch & Rosenfeld 2007 (S023), Gomez et al. 2005 (S022) for syncopation measures; independent implementation |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/analysis/metric_registry.h  # + RhythmSettings, rhythmSettingsFrom, computeRhythmDescriptors, metricLevel, interOnsetHistogram
src/analysis/metric_rhythm.cpp                  # new
src/analysis/metric_families.h                  # + rhythmSpecs, computeRhythmMetrics
src/analysis/metric_registry.cpp                # append family (metadata settings)
tests/tools/metric_tool.cpp                     # dump: metadata map (additive)
tests/unit/test_metric_rhythm.cpp               # new
tests/oracles/metric_family_oracle.py           # + rhythm section
docs/metrics/*                                  # regenerated + round2-families.md rhythm section
```

## Complexity Tracking

None.
