# Implementation Plan: MG-273 Metric calibration

**Branch**: `worktree-agent-ace89066549200fa2` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `include/midigenesis/analysis/calibration.h` and Qt-free `src/analysis/calibration.cpp`:
`syntheticCalibrationSet()` builds the labelled original reference pieces (3 styles x 12 variants, fixed split);
`calibrateMetrics(refs)` computes every symbolic registered metric on every reference (baseline via
`computeMetrics`, round-2 families via the existing internal `detail::computeFamilyMetrics`; audio not
calibrated), derives per (style, metric) distributions, quantiles (Hyndman-Fan definition 7), bands, confidence
and held-out coverage; `calibratedFit(value, target)` is a two-sided distance-to-band fit; `sensitivitySweep(c,
perturbation, steps)` reports per-metric reactions; `calibrationReportJson(profile)` exports a deterministic
report. The existing advisory table (`styleTargets`, `interpretMetric`) is untouched; a new
`interpretCalibrated(value, profile, style)` reads calibrated bands and falls back to the advisory range.
`metric_tool calibrate` prints the report with the per-split values so an independent Python oracle
(`statistics.quantiles(method="inclusive")`, also definition 7) recomputes quantiles, bands and coverage.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Python 3 stdlib oracle

**Primary Dependencies**: mg_core only (registry, `computeMetrics`, `detail::computeFamilyMetrics`, `TimeMap`, theory chords)

**Storage**: none (report is a returned string; docs record a measured summary)

**Testing**: QtTest `test_calibration`; new CTest `oracle.metric_calibration`; `core.metric_baseline`; existing metric suites unchanged

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: built-in calibration (36 pieces of 8 bars, ~103 symbolic metrics) under 20 s in Debug

**Constraints**: read-only, deterministic, offline; baseline byte-identical; registry unchanged (110); no human data; protocol held-out prompts never read

**Scale/Scope**: new API; 0 registry metrics

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: pure functions of the reference set; no I/O |
| III Modular engines | Pass: reuses registry computations; existing functions unchanged |
| IV MIDI correctness | Not affected (perturbations operate on copies) |
| V Test-first | Pass: red build to `.autonomy/evidence/MG-273/red-phase-build.log` |
| VI Honest quality | Pass: references labelled synthetic originals; bands describe them, not real genres; confidence < 1; fit is a distance, never a quality score; no maximize-everything |
| VII Provenance | Pass: references are original project material; Hyndman and Fan 1996 recorded as S110 (bibliographic record verified via Crossref) |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/analysis/calibration.h   # new: CalibrationSplit, CalibrationReference, TargetDistribution, CalibrationProfile,
                                             #      syntheticCalibrationSet, calibrateMetrics, calibratedFit, interpretCalibrated,
                                             #      Perturbation, SensitivitySweep, sensitivitySweep, calibrationReportJson, quantile7
src/analysis/calibration.cpp                 # new
tests/unit/test_calibration.cpp              # new
tests/tools/metric_tool.cpp                  # + `calibrate` (additive)
tests/oracles/calibration_oracle.py          # new independent oracle
tests/CMakeLists.txt                         # + oracle.metric_calibration
docs/metrics/calibration.md                  # new: method, labels, measured summary, limitations
docs/research/{source-register.md,sources.json,round2-musical-intelligence.md}  # + S110 Hyndman and Fan 1996
```

## Complexity Tracking

None.
