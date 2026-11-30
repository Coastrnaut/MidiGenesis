# Implementation Plan: MG-262 Tonal tension descriptors

**Branch**: `worktree-agent-a698a932ba2dd3cbd` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add the `tension` family (5 descriptors) in Qt-free `src/analysis/metric_tension.cpp`, appended after
`voice`. Per-bar windows (meter map) carry a duration-weighted circle-of-fifths centroid; dispersion =
1 - resultant length; distance to key = distance from the local tonic-triad centroid; proxy = equal mix.
Public API `tonalTensionCurve(c)` returns the per-bar windows. `metric_tool dump` gains meters, key
changes and section bars/tension fields so the Python oracle can recompute windows independently.
Baseline, catalog and composite untouched.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Python 3 stdlib oracle

**Primary Dependencies**: mg_core (TimeMap meter map, KeyChange, Section, theory::pc)

**Storage**: none

**Testing**: QtTest `test_metric_tension`; `oracle.metric_families`; `core.metric_baseline`; `benchmark.round1_baseline`

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: O(notes x bars spanned per note); reference song (~160 bars) well under 1 s Debug

**Constraints**: baseline byte-identical; deterministic (fixed 12-entry cos/sin table); no Qt; no third-party code; analysis only (no generation mechanism)

**Scale/Scope**: 5 metrics; registry 63 -> 68

## Constitution Check

| Principle | Status |
|---|---|
| I, II, III | Pass |
| IV | Not affected |
| V Test-first | Pass: red build to `.autonomy/evidence/MG-262/red-phase-build.log`; oracle extension |
| VI Honest quality | Pass: "tonal tension proxy" wording, no perception/emotion claim, Farbood (S009) caveat recorded |
| VII Provenance/licence | Pass: S007, S008, S010, S012 cited; reimplementation from mathematical description |

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/262-mg-262-tonal-tension-descriptors/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/tension-metrics-api.md
├── checklists/requirements.md, metric-quality.md
└── tasks.md
```

### Source Code

```text
include/midigenesis/analysis/metric_registry.h  # + TensionWindow, tonalTensionCurve
src/analysis/metric_tension.cpp                 # new
src/analysis/metric_families.h                  # + tensionSpecs, computeTensionMetrics
src/analysis/metric_registry.cpp                # append family
tests/tools/metric_tool.cpp                     # dump: meters, key_changes, section start_bar/bars/tension, ppq
tests/unit/test_metric_tension.cpp              # new
tests/oracles/metric_family_oracle.py           # + tension section
docs/metrics/*                                  # regenerated + round2-families.md tension section
```

## Complexity Tracking

None.
