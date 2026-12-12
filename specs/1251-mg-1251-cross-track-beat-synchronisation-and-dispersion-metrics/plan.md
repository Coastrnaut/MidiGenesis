# Implementation Plan: Cross-track beat synchronisation and dispersion metrics

**Branch**: `feat/mg-1248-1252-metrics` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1251-mg-1251-cross-track-beat-synchronisation-and-dispersion-metrics/spec.md`

## Summary

Add `rhythm.cross_track_beat_sync` (CBS, mean pairwise Jaccard of beat-onset sets) and `rhythm.cross_track_beat_dispersion` (CBD, mean per-beat standard deviation of onset offsets, in beats) over all tracks (SyncTrack 2026, arXiv:2603.01101 Sec 4).

The five features MG-1248..MG-1252 share one new metric family `literature` in one new Qt-free source file
`src/analysis/metric_literature.cpp` (specs and computation, appended after the seam family in the registry). Each
feature owns its own spec entries and compute block in that file, its own test mode in one test program, and its own
relation-declaration rows.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets; Linux/macOS CI builds the same sources)

**Primary Dependencies**: mg_core only (analysis unit); no Qt, no network

**Storage**: N/A (values computed on demand; committed docs regenerated from the registry)

**Testing**: CTest `core.literature_beat_sync` (mg_core_tests `literature_metrics_check beat_sync`), CTest `mcp.literature_metrics`
(mg_mcp: `metrics.catalog` lists the ids, `evaluate.metrics` returns them), existing `core.metric_baseline` (catalog
golden freshness), `core.r6_metric_relation_declarations`, `core.r6_metric_validity`, `core.r6_metric_cards`

**Target Platform**: Windows x64 (runs of record), Linux and macOS development builds

**Project Type**: desktop studio with a Qt-free core library

**Performance Goals**: metric computation linear in notes (MG-1250: cubic in bars, capped at 256 bars)

**Constraints**: mg_core never links Qt; existing metric values, ids and order unchanged; no round wording in tests

**Scale/Scope**: 2 new registry id(s): `rhythm.cross_track_beat_sync`, `rhythm.cross_track_beat_dispersion`

## Constitution Check

- Principle I (platforms): Windows primary; code is portable C++ with no platform seams. PASS.
- Qt-free core: the computation lives in src/analysis (mg_core); guarded by the configure-time link check and
  `governance.qt_free_core`. PASS.
- Offline default: no provider, no network. PASS.
- Metrics are diagnostics, not quality (registry note, card interpretation "diagnostic, not quality"). PASS.
- Research provenance: the literature source is the registered style-bands source record; no copied music. PASS.
- Historical fixtures preserved: baseline snapshot and existing family values unchanged; registry grows by appending.
  PASS.

Post-design re-check: no violation introduced by the design below. PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1251-mg-1251-cross-track-beat-synchronisation-and-dispersion-metrics/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/metric.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/analysis/metric_literature.cpp     # family `literature`: specs + compute (new, shared by the group)
src/analysis/metric_literature.h       # literatureSpecs(), computeLiteratureMetrics() declarations (metric_families.h is seam-frozen)
src/analysis/metric_registry.cpp       # append family to buildRegistry, computeExtendedMetrics, computeFamilyMetrics
src/analysis/metric_relations_data.cpp # relation rows for the new ids
tests/core_standalone/literature_metrics_check.cpp      # planted fixtures, one mode per feature
tests/core_standalone/literature_metrics_mcp_check.cpp  # metrics.catalog + evaluate.metrics through mg_mcp
tests/core/CMakeLists.txt              # CTest registrations
docs/metrics/metric-registry.json, docs/lab/reference/metrics/metric-catalog.md  # regenerated catalog golden
docs/lab/engineering/rounds/round6/metric-relations.md, metric-validity.md, metric card pages  # regenerated
```

**Structure Decision**: one family file for the group (one subsystem); each feature's block is self-contained.

## Algorithm

1. beat = ticksPerBeat(0), tol = beat/8. 2. Per track: for each note (duration > 0) b = floor((start + beat/2) / beat); d = start - b*beat; if |d| <= tol keep the smallest |d| per b (ties: earlier). 3. Tracks with >= 4 beat onsets take part; fewer than 2: both unknown. 4. CBS = mean over pairs |A and B| / |A or B|. 5. For beats in >= 2 tracks: population std of offsets / beat; CBD = mean; none: CBD unknown. normalized CBD = min(1, CBD/0.125). confidence = min(1, |union| / 64).

## Complexity Tracking

No constitution violations.
