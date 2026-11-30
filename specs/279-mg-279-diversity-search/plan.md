# Implementation Plan: MG-279 Diversity search

**Branch**: `worktree-agent-aa0a7f043a17cf4b0` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `include/midigenesis/evolution/diversity_search.h` (novelty archive, quality-diversity grid, deterministic
crowding, a header-only generic search driver `runDiversitySearch<G>`) and `src/evolution/diversity_search.cpp`
(archive/grid/crowding implementations, config validation, report JSON, and the Composition wrapper
`diversitySearchCompositions`). The wrapper uses MG-277 operators for variation and round-1 baseline metric
values (`analysis::metricCatalog`, `computeMetrics`, `findMetric`) as descriptors; its report adds MG-270
`analyzeBatchDiversity` figures. Nothing in the existing generation or evolution path calls it.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core: MG-277 catalog, analysis public API (baseline metrics, MG-270 batch diversity), core Json/Random/Result

**Storage**: none (report as canonical JSON)

**Testing**: QtTest `test_diversity_search`: hand oracles (novelty, grid, crowding), toy problem (exact QD optimum, novelty coverage, two-niche crowding), composition search (validity, locks, determinism, errors)

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: toy searches up to 4 000 evaluations in well under a second; composition search of 40 evaluations a few seconds in Debug

**Constraints**: deterministic per seed; evaluation budget always enforced; grid <= 1 000 000 cells; archive bounded by capacity

**Scale/Scope**: 1 header, 1 source, 1 test

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass |
| III Modular engines | Pass: research candidates, opt-in, analysis used through its public API only |
| IV Locks | Pass: variation only through MG-277 (locks honoured) |
| V Test-first | Pass: red log `.autonomy/evidence/MG-279/red-phase-build.log` |
| VI Honest quality | Pass: report states descriptor statistics, not quality |
| VII Provenance | Pass: independent implementations of published algorithms (research.md) |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/evolution/diversity_search.h
src/evolution/diversity_search.cpp
tests/unit/test_diversity_search.cpp
docs/evolution/mutation-catalog.md   # + diversity search section
docs/research/round2-musical-intelligence.md  # + MG-277..MG-280 entries and literature pending register verification
```

## Complexity Tracking

None.
