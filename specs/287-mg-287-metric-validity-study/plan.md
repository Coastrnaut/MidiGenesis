# Implementation Plan: MG-287 Metric validity study

**Branch**: `worktree-agent-ace1233ba474d8409` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

1. `include/midigenesis/analysis/metric_validity.h` + `src/analysis/metric_validity.cpp` (namespace `mg::validity`,
   Qt-free, deterministic):
   - Statistics: `spearman` (Pearson on mid-ranks), `kendallTauB`, `correlate` (pairwise exclusion of unknowns,
     percentile bootstrap over pairs, permutation p for rho), `krippendorffAlpha` (interval and ordinal, coincidence
     matrix, missing values allowed).
   - Human validity (`metricHumanValidity`): MG-285 `RatingData` + per-stimulus metric table -> rater mean per stimulus,
     correlations per (metric, scale), Holm across metrics per scale, provenance label; reliability per scale.
   - No-human checks on the MG-273 synthetic reference set: `invarianceChecks` (MG-273 tempo and velocity sweeps),
     `knownGroups` (seeded pitch shuffle of every pitched non-drum track, stated expectations: lower or unchanged),
     `gamingProbe` (`evo::randomMutationSearch` on one metric, 40 proposals, six pieces), `rankStability` (from the
     committed MG-286 report JSON).
   - `runValidityStudy` -> `ValidityReport`; `reportToJson` deterministic; human sections "blocked".
2. `tests/tools/validity_tool.cpp`: `run REPO [--out FILE]`, `check REPO` (regenerate and compare the committed
   report), `stats spearman|kendall|alpha-interval|alpha-ordinal ...` for the oracle.
3. `tests/oracles/validity_stats_oracle.py`: stdlib Spearman, Kendall tau-b (pair counting) and Krippendorff alpha
   (pair enumeration) on constructed cases -> CTest `oracle.validity_statistics`.
4. Committed outputs: `docs/metrics/validity-study.json` and `docs/metrics/validity-study.md`; CTest
   `metrics.validity_report` (`validity_tool check`).
5. Tests: QtTest `test_metric_validity` (hand values, undefined cases, alpha identities, synthetic correlation
   recovery and null coverage, labelled synthetic human-validity report, blocked status, small no-human checks,
   determinism); core standalone step.
6. Register: S117 Spearman (1904), S118 Kendall (1938), S119 Cronbach and Meehl (1955); S040 reused.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Python 3 stdlib oracle

**Primary Dependencies**: mg_core: `analysis::syntheticCalibrationSet`, `sensitivitySweep`, `computeSymbolicMetrics`,
`evo::randomMutationSearch`, `study::RatingData`, `mg::stats`

**Storage**: JSON + Markdown under docs/metrics

**Testing**: QtTest, standalone check, oracle, report check

**Target Platform**: Windows x64 native

**Project Type**: core library + tool + committed report

**Performance Goals**: full no-human study < 2 minutes in Release

**Constraints**: no human data, labelled synthetic data only, deterministic, no holdout

**Scale/Scope**: 1 header, 1 source, 1 tool, 1 oracle, 1 test, 2 docs

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass |
| III Modular | Pass: new analysis module, reuses MG-273/281/285/286 |
| IV MIDI | N/A |
| V Test-first | Pass: red log `.autonomy/evidence/MG-287/red-phase-build.log` |
| VI Honest quality | Pass: human parts blocked; failures listed; expectations stated before results |
| VII Provenance | Pass: original constructed fixtures; sources registered |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/analysis/metric_validity.h
src/analysis/metric_validity.cpp
tests/unit/test_metric_validity.cpp
tests/tools/validity_tool.cpp
tests/oracles/validity_stats_oracle.py
tests/core_standalone/evaluation_check.cpp   # + MG-287 step
tests/CMakeLists.txt
docs/metrics/validity-study.json
docs/metrics/validity-study.md
docs/research/{sources.json,source-register.md,round2-musical-intelligence.md}
```

## Complexity Tracking

None.
