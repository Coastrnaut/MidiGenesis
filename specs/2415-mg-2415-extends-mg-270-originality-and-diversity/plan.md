# Implementation Plan: MG-2415 Batch diversity compared with the reference set's own diversity

**Branch**: `feat/spec-ahead-10` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`analyzeBatchDiversity` (`src/analysis/diversity.cpp`, MG-270) already fingerprints the references (lines 153-157)
and the batch (line 121). After the coverage block (line 189) it computes, from those same fingerprints, the reference
set's duplicate rate and nearest-neighbour figures, the three mean pairwise distances and the three differences, and
stores them in a new `ReferenceComparison` member of `BatchDiversityReport`. Nothing earlier in the function changes,
so every MG-270 value stays identical.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: `include/midigenesis/analysis/diversity.h` (`DiversityOptions`, `BatchDiversityReport`, `analyzeBatchDiversity`), `src/analysis/diversity.cpp` (`jaccard`, lines 110-190); callers `src/evolution/diversity_search.cpp` line 310 (passes no references, reads only duplicate rate and mean nearest) and `tests/tools/metric_tool.cpp` line 222 (writes chosen fields only; left unchanged) | **Storage**: none

**Testing**: CTest; new `tests/core_standalone/diversity_reference_check.cpp` (modes `ac01`, `planted`, `unchanged`) registered in `tests/core/CMakeLists.txt` after `core.diversity_descriptor_rule` (line 161)

**Target Platform**: Windows x64 of record; Linux, macOS | **Project Type**: Qt-free core analysis

**Performance Goals**: O(R^2 + B*R + B^2) Jaccard comparisons, the same order as today's coverage block | **Constraints**: MG-270 values, provenance rule and disclaimer unchanged; no metric, CHART input or registry row; offline

**Scale/Scope**: about 1.5 h; no split; no GUI part

## Constitution Check

II PASS (deterministic, fixed order); V PASS (planted reversal); VI PASS (disclaimer kept, a description not a judgement). Post-design PASS.

## Design

- `struct ReferenceComparison { bool duplicateRateKnown=false; double duplicateRate=0; bool nearestKnown=false; double meanNearestDistance=0, minNearestDistance=0; bool batchPairsKnown=false; double batchMeanPairDistance=0; bool referencePairsKnown=false; double referenceMeanPairDistance=0; bool betweenKnown=false; double betweenMeanDistance=0; bool duplicateRateDeltaKnown=false; double duplicateRateDelta=0; bool nearestDeltaKnown=false; double meanNearestDelta=0; bool pairDeltaKnown=false; double meanPairDelta=0; };` and `ReferenceComparison referenceComparison;` in `BatchDiversityReport`.
- Reference duplicates: for reference r in given order, a duplicate when some earlier q has Jaccard >= `duplicateThreshold`; known with >= 2 fingerprinted references. Nearest: min distance to another reference; known with >= 2.
- Mean pair distance: unordered pairs (i < j) of fingerprinted items; known with >= 1 pair. Between: all batch x reference pairs; known with >= 1 of each.
- Deltas: batch minus reference, known only when both sides are known.

## Files

| File | Change |
|------|--------|
| `include/midigenesis/analysis/diversity.h` | `ReferenceComparison`, member, comment naming MG-2415 |
| `src/analysis/diversity.cpp` | the computation after line 189 |
| `tests/core_standalone/diversity_reference_check.cpp` (new), `tests/core/CMakeLists.txt` | the three modes |

## Tests and planted faults

- `backlog.r8_142.ac01` (mode `ac01`): four batch songs (two near copies, similarity >= 0.8) and four distinct references built in the check from original synthetic lines; expected batch duplicate rate 0.25 vs reference 0 (`duplicateRateDelta` +0.25), a lower batch mean nearest distance (`meanNearestDelta` < 0, exact value computed by hand in the check), all to 1e-12; fewer than two references -> every reference figure and delta unknown.
- `backlog.r8_142.ac01_planted` (mode `planted`): the checker run on a copy of the report with `referenceComparison` reset to its default (what MG-270 at its passed state yields) must fail; PASS `diversity_reference_check planted: OK [(]reverted report rejected[)]`.
- `backlog.r8_142.unchanged` (mode `unchanged`): every MG-270 field equals literal values recorded in the check from a branch-base run (and the existing MG-270 golden in `core.r6_simrepr_deterministic` stays green), on lines built like those of `tests/unit/test_diversity.cpp`.
- Regression: `^(backlog\.r8_142\..*|core\.diversity_descriptor_rule|core\.r6_all_voices_fingerprint|core\.r6_simrepr_deterministic|test_diversity)$` (`test_diversity` is the Qt unit test from `tests/qt/CMakeLists.txt` line 17; `core.r6_simrepr_deterministic` holds the MG-270 batch diversity golden).

## Complexity Tracking

None.
