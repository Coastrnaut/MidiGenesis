# Implementation Plan: Structureness indicator metric

**Branch**: `feat/mg-1248-1252-metrics` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1250-mg-1250-structureness-indicator-metric/spec.md`

## Summary

Add `form.structureness_short|mid|long`: maximum segment fitness (harmonic mean of repetition score and coverage, Muller et al.) over a bar-level pitch-class self-similarity matrix, at 2-4, 5-8 and 9-16 bar scales (Wu and Yang 2020, arXiv:2008.01307 Sec 5.4).

The five features MG-1248..MG-1252 share one new metric family `literature` in one new Qt-free source file
`src/analysis/metric_literature.cpp` (specs and computation, appended after the seam family in the registry). Each
feature owns its own spec entries and compute block in that file, its own test mode in one test program, and its own
relation-declaration rows.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets; Linux/macOS CI builds the same sources)

**Primary Dependencies**: mg_core only (analysis unit); no Qt, no network

**Storage**: N/A (values computed on demand; committed docs regenerated from the registry)

**Testing**: CTest `core.literature_structureness` (mg_core_tests `literature_metrics_check structureness`), CTest `mcp.literature_metrics`
(mg_mcp: `metrics.catalog` lists the ids, `evaluate.metrics` returns them), existing `core.metric_baseline` (catalog
golden freshness), `core.r6_metric_relation_declarations`, `core.r6_metric_validity`, `core.r6_metric_cards`

**Target Platform**: Windows x64 (runs of record), Linux and macOS development builds

**Project Type**: desktop studio with a Qt-free core library

**Performance Goals**: metric computation linear in notes (MG-1250: cubic in bars, capped at 256 bars)

**Constraints**: mg_core never links Qt; existing metric values, ids and order unchanged; no round wording in tests

**Scale/Scope**: 3 new registry id(s): `form.structureness_short`, `form.structureness_mid`, `form.structureness_long`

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
specs/1250-mg-1250-structureness-indicator-metric/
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

1. Bars: starts barToTick(b) for b = 0.. while start < song end (last pitched note end), capped at 256 bars. 2. Profile[b][pc] = overlap ticks of pitched non-drum notes in bar b. 3. S[i][j] = cosine (0 when a norm is 0). 4. For each scale (lo, hi): if N < 2*lo unknown. For l in lo..min(hi, N/2), s in 0..N-l: candidates t (t+l <= N, |t-s| >= l) with sim = mean_i S[s+i][t+i]; sort by sim desc, t asc; accept sim >= 0.75 when not overlapping s-block or accepted ones. k accepted: score = mean sim, cov = k*l/N, fit = 2*score*cov/(score+cov). SI = max fit (ties: first found); raw = normalized = SI; confidence = min(1, N/32).

## Complexity Tracking

No constitution violations.
