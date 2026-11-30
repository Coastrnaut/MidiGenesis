# Implementation Plan: MG-274 Multiobjective ranking

**Branch**: `worktree-agent-ace89066549200fa2` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `include/midigenesis/analysis/ranking.h` and Qt-free `src/analysis/ranking.cpp`. Candidates are (id, metric
values) pairs, so any source of `MetricValue` vectors (registry, `computeSymbolicMetrics`, stored candidates) can
be ranked. `rankCandidates(candidates, options)` maps each objective to the common 0..1 scale (more / less / target
band), builds non-dominated fronts by repeated non-dominated sorting with an explicit unknown policy, computes
crowding distance and the preference score, orders candidates, and selects a diversity archive.
`objectivesFromCalibration(profile, style, metricIds)` turns MG-273 calibrated bands into target objectives.
`objectiveDominates(a, b, policy)` is exposed for tests. `rankingJson(result)` exports the result.
`metric_tool rank-synthetic` ranks the deterministic synthetic oracle set (240 candidates, 3 objectives, 0.1 grid,
about 10% unknown) under both policies and prints JSON; `tests/oracles/ranking_oracle.py` recomputes dominance and
fronts by brute force (CTest `oracle.multiobjective_ranking`). The existing composite score, weight profiles and
the MG-115 dashboard ranking are untouched.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Python 3 stdlib oracle

**Primary Dependencies**: mg_core only (registry for id validation, MG-273 calibration types)

**Storage**: none

**Testing**: QtTest `test_ranking`; CTest `oracle.multiobjective_ranking`; existing suites unchanged

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: O(n^2 m) sorting; 240 candidates x 3 objectives well under 1 s

**Constraints**: deterministic; read-only; unknowns never scored as 0 by default; no change to existing scoring

**Scale/Scope**: new API; 0 registry metrics

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass |
| III Modular engines | Pass: new module; consumes metric vectors and MG-273 targets; no existing function changed |
| IV MIDI correctness | Not affected |
| V Test-first | Pass: red build to `.autonomy/evidence/MG-274/red-phase-build.log` |
| VI Honest quality | Pass: fronts are trade-off sets, objective values are distances to stated preferences, unknowns listed; no quality verdict |
| VII Provenance | Pass: Pareto dominance, non-dominated sorting and crowding distance after Deb et al. 2002 (new register S111, Crossref verified); own implementation |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/analysis/ranking.h   # new
src/analysis/ranking.cpp                 # new
tests/unit/test_ranking.cpp              # new
tests/tools/metric_tool.cpp              # + rank-synthetic (additive)
tests/oracles/ranking_oracle.py          # new
tests/CMakeLists.txt                     # + oracle.multiobjective_ranking
docs/metrics/ranking.md                  # new
docs/research/{sources.json,source-register.md,round2-musical-intelligence.md}  # + S111 Deb et al. 2002
```

## Complexity Tracking

None.
