# Implementation Plan: MG-258 Pitch statistics

**Branch**: `worktree-agent-a294d65e9bdf6786d` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add the `pitch` metric family (6 metrics) to the mg.metrics.v1 registry as Qt-free code in
`src/analysis/metric_pitch.cpp`, wired through internal hooks in `metric_families.h`, so that
`computeExtendedMetrics()`/`computeAllMetrics()` return them after the 39 frozen baseline entries.
Add `registerHistogramDistance(a, b)`. Tests: analytic QtTest fixtures with hand arithmetic,
transposition and unknown cases; an independent Python stdlib oracle (`tests/oracles/metric_family_oracle.py`)
recomputes the family from note data dumped by `metric_tool dump <fixture>` (CTest `oracle.metric_families`).

## Technical Context

**Language/Version**: C++20, MSVC, /W4 /WX; Python 3.10+ stdlib for the oracle (development only)

**Primary Dependencies**: mg_core (theory::pc), no Qt in the implementation

**Storage**: none (regenerated docs `docs/metrics/metric-catalog.md`, `metric-registry.json`)

**Testing**: QtTest `tests/unit/test_metric_pitch.cpp`; CTest `oracle.metric_families`; existing `core.metric_baseline`

**Target Platform**: Windows x64 native

**Project Type**: core library + tools

**Performance Goals**: O(notes log notes) per composition; reference song < 50 ms in Release

**Constraints**: baseline values byte-identical; deterministic; no Qt in mg_core

**Scale/Scope**: 6 metrics, registry 39 -> 45

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: pure functions over the Composition |
| III Modular | Pass: analysis module; generators untouched |
| V Test-first evidence | Pass: red-phase build log before implementation; oracle |
| VI Honest quality | Pass: descriptors, advisory targets, no taste claim |
| VII Provenance | Pass: formulas are textbook (Shannon entropy, Jensen-Shannon divergence); research register R04-R06 consulted for naming only |

Post-design re-check: no violations.

## Project Structure

```text
src/analysis/metric_pitch.cpp            # pitch family specs + computation + registerHistogramDistance
src/analysis/metric_families.h           # + pitchSpecs(), computePitchMetrics(), shared helpers (skyline, entropy, JSD)
src/analysis/metric_registry.cpp         # append pitch specs; computeExtendedMetrics calls the family
include/midigenesis/analysis/metric_registry.h  # + registerHistogramDistance
tests/unit/test_metric_pitch.cpp         # analytic/transposition/unknown/non-redundancy tests
tests/tools/metric_tool.cpp              # + `dump <fixture>` (notes, sections, extended metrics as JSON)
tests/oracles/metric_family_oracle.py    # independent recomputation
tests/CMakeLists.txt                     # + oracle.metric_families
docs/metrics/*                           # regenerated catalog/registry, audit updated with non-redundancy notes
```

## Complexity Tracking

None.
