# Implementation Plan: Measured swing ratio metric

**Branch**: `feat/mg-1248-1252-metrics` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1252-mg-1252-measured-swing-ratio-metric/spec.md`

## Summary

Add `rhythm.measured_swing_ratio`: median long/short inter-onset ratio of eighth pairs found in the note timing of every track; the declared swing metadata is never read (Nelias et al. 2022, doi:10.1038/s42005-022-00995-z).

The five features MG-1248..MG-1252 share one new metric family `literature` in one new Qt-free source file
`src/analysis/metric_literature.cpp` (specs and computation, appended after the seam family in the registry). Each
feature owns its own spec entries and compute block in that file, its own test mode in one test program, and its own
relation-declaration rows.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets; Linux/macOS CI builds the same sources)

**Primary Dependencies**: mg_core only (analysis unit); no Qt, no network

**Storage**: N/A (values computed on demand; committed docs regenerated from the registry)

**Testing**: CTest `core.literature_swing_ratio` (mg_core_tests `literature_metrics_check swing_ratio`), CTest `mcp.literature_metrics`
(mg_mcp: `metrics.catalog` lists the ids, `evaluate.metrics` returns them), existing `core.metric_baseline` (catalog
golden freshness), `core.r6_metric_relation_declarations`, `core.r6_metric_validity`, `core.r6_metric_cards`

**Target Platform**: Windows x64 (runs of record), Linux and macOS development builds

**Project Type**: desktop studio with a Qt-free core library

**Performance Goals**: metric computation linear in notes (MG-1250: cubic in bars, capped at 256 bars)

**Constraints**: mg_core never links Qt; existing metric values, ids and order unchanged; no round wording in tests

**Scale/Scope**: 1 new registry id(s): `rhythm.measured_swing_ratio`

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
specs/1252-mg-1252-measured-swing-ratio-metric/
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

1. beat = ticksPerBeat(0), tol = beat/12. 2. Per track: sorted distinct onsets of notes with duration > 0. For each onset o0 with o0 within tol of a beat tick B: next onset o1 with 0.4*beat <= o1 - B <= 0.8*beat, then next onset o2 within tol of B + beat, and no onset strictly between o0 and o1 or o1 and o2; ratio = (o1-o0)/(o2-o1). 3. Fewer than 4 pairs: unknown. 4. raw = median; normalized = clamp((raw-1)/2); confidence = min(1, pairs/32).

## Complexity Tracking

No constitution violations.
