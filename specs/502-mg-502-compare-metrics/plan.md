# Implementation Plan: MG-502 Compare metrics

**Branch**: `502-mg-502-compare-metrics` (worktree branch `worktree-agent-a3ec55a21e8212cf4`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free metric comparison in `mg_core` (`include/midigenesis/orchestration/compare_metrics.h`,
`src/orchestration/compare_metrics.cpp`). `compareCandidateMetrics(song, request)` loads 1..8 stored candidates through
MG-363 `loadCandidate` (record, patch and version hash-verified) and, by default, the base version of the first
candidate (`snapshotAt` with its token checked against the record), computes the symbolic metric registry
(`analysis::computeSymbolicMetrics`) on every column, and builds one row per chosen metric: raw value and units,
normalized value, confidence, unknown flag and explanation, direction and confidence rule from the registry spec,
advisory target range (style table `findStyleTarget`, else the registry's neutral range) with the fit from
`interpretMetric`, and differences from the reference column with the lower confidence. Localized findings come from
`analysis::localizeMetric` on each candidate column (flagged slices, at most five per candidate and metric; default
metrics = up to three known metrics with the largest absolute difference). Provenance: per column record, task, role,
profile, model, mock, version, verified hash and base; metric schema and registry size; style and its source; whether the
measures stored in the candidate record (baseline metrics) agree with the recomputed ones; and a SHA-256 fingerprint of
the canonical comparison JSON. Nothing is written; no aggregate score exists in the type. The undocked Qt
`CompareMetricsPanel` shows it.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the panel.

**Primary Dependencies**: MG-363 candidate store, MG-257..275 metric registry (`computeSymbolicMetrics`,
`findMetricSpec`, `interpretMetric`, `findStyleTarget`, `styleFrom`, `localizeMetric`), `sha256Hex`, `Json`.

**Storage**: none (read-only; works on read-only workspaces).

**Testing**: `core.compare_metrics` (Qt-free) on the shared session mode fixture: two scripted candidates of bass@s01
plus base; oracle = independent `computeSymbolicMetrics` on the loaded versions; unknown rows (a harmony metric on a
chordless song) without numbers; target fits equal `interpretMetric` for no style and a chosen style; differences only
when both known; findings equal `localizeMetric` flagged slices; provenance fields; fingerprint identical twice and after
reopen and different after changing the candidate set; no forbidden phrases; refusals (0 or 9 candidates, duplicate,
unknown record, unregistered metric) with 0 events written; read-only workspace compares; timing of 8 columns.
`test_compare_metrics_panel` (offscreen): spoken names, keyboard Compare, table, changed-only filter, provenance.

**Constraints**: Qt-free, no network, deterministic.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free, deterministic core | Pass. |
| V Test-first | Pass: red log before implementation. |
| VI Honest metrics, no quality claims | Pass: no score field; disclaimer; unknown never zero. |
| VII Provenance | Pass: S890 registered; comparison provenance and fingerprint. |
| Studio 2.0 (single workspace service, no competing scores) | Pass: reads stored versions only. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/compare_metrics.h, src/orchestration/compare_metrics.cpp
src/gui/compare_metrics_panel.{h,cpp}
tests/core_standalone/compare_metrics_check.cpp, tests/candidate_feedback.cmake (new, MG-502..506),
tests/gui/test_compare_metrics_panel.cpp
docs/round3/research/mg-502-compare-metrics.md, docs/research/*, docs/round3/ux/capability-map.md
```

## Thread and transaction boundaries

One read snapshot per loaded record (MG-363 loaders); no write transaction. The panel computes on the UI thread (a
20-bar comparison is small; measured in the core test); a background job is not needed for this scope.

## Complexity Tracking

None.
