# Implementation Plan: MG-2420 Validity directions, stratified ranking, per-track rhythm (extends MG-287)

**Branch**: `feat/spec-ahead-10` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2420-mg-2420-extends-mg-287-metric-validity-study/spec.md`

## Summary

Add an opt-in extension block to the MG-287 validity study: direction fields per invariance and known-groups row,
a stratified (per-prompt) arm ranking beside the pooled one, and per-track readings of rhythm-family metrics through
MG-272 track slices. The committed `validity-study.json` and every metric value stay byte-identical.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (analysis, validity) | **Storage**: N/A (JSON printed)

**Testing**: CTest; one standalone core check with cases ac01..ac03; the existing `validity_tool check` stays green

**Target Platform**: Windows x64 of record; Linux and macOS development | **Project Type**: Qt-free core library

**Performance Goals**: the extension block adds under 2 s to a validity run on the synthetic reference set

**Constraints**: Qt-free, offline, deterministic; no metric registry rows; no metric value or CHART input changes

**Scale/Scope**: about 2 h

## Constitution Check

- II offline deterministic core: PASS. V proportionate verification: three planted cases. PASS
- VI honest quality: no human-rating claim (MG-285 blocked text unchanged); per-track reading is a diagnostic. PASS
- Post-design: PASS.

## Files (opened and checked)

| File | Change |
|------|--------|
| `include/midigenesis/analysis/metric_validity.h` | add `DirectionReading`, `StratifiedRanking`, `PerTrackReading`, `ValidityExtension`, `runValidityExtension(report, refs, benchmark)` and `extensionToJson`; existing structs and `reportToJson` unchanged |
| `src/analysis/metric_validity.cpp` | implement the three readings; `rankStability` (line 481) is reused read-only for the per-(arm, prompt) values; `invarianceChecks` and `knownGroups` rows read as input |
| `include/midigenesis/analysis/localization.h` | read only: `localizeMetric(..., {Track})` gives per-track readings with the unchanged definition |
| `tests/tools/validity_tool.cpp` | new `extended REPO [--out FILE]` sub-command; `run` and `check` unchanged |
| `tests/core_standalone/mg2420_validity_extension_check.cpp` | new: ac01 (direction fields + planted disagreement), ac02 (planted 4-prompt benchmark JSON in code), ac03 (two-track rhythm piece) |
| `tests/core/CMakeLists.txt` | register `backlog.r8_147.ac01..ac03` on `mg_core_tests` |

## Design

1. Directions: map expectation words per Clarifications; observed per row from `maxAbsChange`/tolerance (invariance)
   and the median signed change (known groups, computed from the same per-piece changes used for `meanChange`).
2. Stratified ranking: from the benchmark JSON build arm -> prompt -> mean over seeds; per prompt with >= 2 valued arms
   rank arms by mean (mid-ranks for ties); order arms by mean rank asc, then id; record strata used/excluded per arm.
3. Per-track rhythm: for each `rhythm.*` metric call `localizeMetric(c, id, {SliceKind::Track})`; report each track
   slice value or unknown with its explanation beside `global`.
4. Error: non-rhythm id -> `validity.not_rhythm_metric`.

## Planted faults

- ac01: direction fields omitted -> fails. ac02: stratified ranking replaced by the pooled one -> the planted reversal
  is missing -> fails. ac03: per-track list empty (combined only) -> fails. Switch `MG2420_PLANT=acNN` in the check.

## Needs research or owner ruling

- Changing any rhythm metric to read tracks separately, or adding a per-track rhythm metric, is not planned.

## Splits

- Metric details display in src/gui: studio window slot.

## Complexity Tracking

None.
