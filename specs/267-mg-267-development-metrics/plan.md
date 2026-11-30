# Implementation Plan: MG-267 Development metrics

**Branch**: `worktree-agent-a44911bbfdb06deb1` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add the `development` family (5 metrics) in Qt-free `src/analysis/metric_development.cpp`, appended after
`form`. Works on the baseline melody line (`detail::melodyLineOf`): interval and inter-onset sequences, cells
of four intervals with cell 0 as the opening motif, per-cell transformation classes in a fixed priority,
Levenshtein distance to the motif, sliding exact motif returns and sliding-window novelty. Public API:
`developmentCellClasses(c)`, `motifReturnTicks(c)`, `computeDevelopmentDescriptors(c)`.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Python 3 stdlib oracle

**Primary Dependencies**: mg_core (`detail::melodyLineOf`, registry helpers); no generator code is called

**Storage**: none

**Testing**: QtTest `test_metric_development`; `oracle.metric_families`; `core.metric_baseline`; `benchmark.round1_baseline`

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: O(n) cells x 16 Levenshtein; novelty O(n log n) with a set of windows; returns O(n)

**Constraints**: baseline byte-identical; deterministic; no Qt; no copied code

**Scale/Scope**: 5 metrics; registry 92 -> 97

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass |
| III Modular engines | Pass: new family behind registry hooks; MG-223 generator transforms untouched |
| IV MIDI correctness | Not affected |
| V Test-first | Pass: red build to `.autonomy/evidence/MG-267/red-phase-build.log`; oracle extension |
| VI Honest quality | Pass: four descriptors; balance is a labelled uncalibrated convention (conformance), never a quality score |
| VII Provenance | Pass: Herremans & Chew 2019 (S011, repeated-pattern constraint), Caplin 1998 (S017, basic-idea repetition vocabulary); transformation names are textbook; Levenshtein is public-domain algorithmics |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/analysis/metric_registry.h  # + development API
src/analysis/metric_development.cpp             # new
src/analysis/metric_families.h                  # + developmentSpecs, computeDevelopmentMetrics
src/analysis/metric_registry.cpp                # append family
tests/unit/test_metric_development.cpp          # new: known transforms, developed vs shuffled, unknowns
tests/oracles/metric_family_oracle.py           # + development section
docs/metrics/*                                  # regenerated + round2-families.md section
```

Migration: append-only; dump unchanged.

## Complexity Tracking

None.
