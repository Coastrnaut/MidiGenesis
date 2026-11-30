# Implementation Plan: MG-272 Metric localization

**Branch**: `worktree-agent-ae7e36af59a69472a` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `include/midigenesis/analysis/localization.h` and Qt-free `src/analysis/localization.cpp`:
`localizeMetric(c, metricId, options)` builds bar, track and phrase slices (copies of the composition holding
only the slice's notes), recomputes the metric on each slice with the unchanged registry computation,
derives the median of known slice values per kind, flags slices whose |deviation| >= threshold, ranks them,
attaches confidence and an advisory suggestion, and returns supporting note ids. The input is taken by const
reference and never modified. To compute only what is needed per slice (and never render audio),
`metric_registry.cpp` gains an internal `detail::computeFamilyMetrics(c, family)` that dispatches to the one
round-2 family computation holding the metric (audio refused); `computeExtendedMetrics` is not touched. `metric_tool localize <fixture> <metric>` serves
the oracle.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Python 3 stdlib oracle

**Primary Dependencies**: mg_core only (registry, `computeMetrics`, `detail::melodyPhrases`, `TimeMap`)

**Storage**: none

**Testing**: QtTest `test_localization`; `oracle.metric_families` (localization section: bar and track slices of pitch-family metrics recomputed in Python); `core.metric_baseline`; `benchmark.round1_baseline`; all existing metric tests unchanged

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: one registry computation per slice; reference song (about 130 bars, 8 tracks) under 10 s in Debug for one metric over all kinds

**Constraints**: read-only; deterministic; baseline byte-identical; no metric formula change

**Scale/Scope**: new API; 0 registry metrics

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass |
| III Modular engines | Pass: localization reuses the registry; internal family dispatcher, no existing function changed |
| IV MIDI correctness | Not affected |
| V Test-first | Pass: red build to `.autonomy/evidence/MG-272/red-phase-build.log` |
| VI Honest quality | Pass: suggestions advisory, never applied; slice values carry lower confidence |
| VII Provenance | Pass: Hampel 1974 for median-based robust reference; own implementation |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/analysis/localization.h   # new: SliceKind, MetricSlice, LocalizationOptions, MetricLocalization, localizeMetric
src/analysis/localization.cpp                 # new
src/analysis/metric_families.h                # + computeFamilyMetrics
src/analysis/metric_registry.cpp              # + computeFamilyMetrics dispatcher (existing functions unchanged)
tests/unit/test_localization.cpp              # new: planted dissonance, tracks, phrases, no mutation, suggestions, errors
tests/tools/metric_tool.cpp                   # + `localize <fixture> <metric>` (additive)
tests/oracles/metric_family_oracle.py         # + localization section
docs/metrics/round2-families.md               # + section
```

## Complexity Tracking

None.
