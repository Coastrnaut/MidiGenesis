# Implementation Plan: Melodic anchoring index metric

**Branch**: `feat/mg-1248-1252-metrics` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1249-mg-1249-melodic-anchoring-index-metric/spec.md`

## Summary

Add `harmony.melodic_anchoring_index` (MAI): share of structural melody notes (on a beat, or at least one beat long) whose pitch class is a tone of the chord at the onset; short off-beat inflections are skipped (MPB Corpus, TISMIR 2026, doi:10.5334/tismir.357 Sec 3.3).

The five features MG-1248..MG-1252 share one new metric family `literature` in one new Qt-free source file
`src/analysis/metric_literature.cpp` (specs and computation, appended after the seam family in the registry). Each
feature owns its own spec entries and compute block in that file, its own test mode in one test program, and its own
relation-declaration rows.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets; Linux/macOS CI builds the same sources)

**Primary Dependencies**: mg_core only (analysis unit); no Qt, no network

**Storage**: N/A (values computed on demand; committed docs regenerated from the registry)

**Testing**: CTest `core.literature_anchoring_index` (mg_core_tests `literature_metrics_check anchoring_index`), CTest `mcp.literature_metrics`
(mg_mcp: `metrics.catalog` lists the ids, `evaluate.metrics` returns them), existing `core.metric_baseline` (catalog
golden freshness), `core.r6_metric_relation_declarations`, `core.r6_metric_validity`, `core.r6_metric_cards`

**Target Platform**: Windows x64 (runs of record), Linux and macOS development builds

**Project Type**: desktop studio with a Qt-free core library

**Performance Goals**: metric computation linear in notes (MG-1250: cubic in bars, capped at 256 bars)

**Constraints**: mg_core never links Qt; existing metric values, ids and order unchanged; no round wording in tests

**Scale/Scope**: 1 new registry id(s): `harmony.melodic_anchoring_index`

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
specs/1249-mg-1249-melodic-anchoring-index-metric/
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

1. Empty chord map: unknown. 2. line = melodyLineOf(c); empty: unknown. 3. beat = timeMap.ticksPerBeat(0). For each note with duration > 0: structural when start % beat == 0 or duration >= beat, else inflections++ and skip. ch = chordSoundingAt(c, start); none: skip; counted++; anchored when pc in chord pcs. 4. counted == 0: unknown "no structural melody note inside a chord span". 5. raw = normalized = anchored / counted; confidence = min(1, counted / 32); explanation names anchored, counted and inflections.

## Complexity Tracking

No constitution violations.
