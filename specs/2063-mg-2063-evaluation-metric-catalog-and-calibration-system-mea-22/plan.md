# Implementation Plan: Versioned voice-pair, closing-tonic and all-lead metrics, and weighted chromaticism (MG-2063)

**Branch**: `feat/w1-metrics-research` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2063-mg-2063-evaluation-metric-catalog-and-calibration-system-mea-22/spec.md`

## Summary

Twelve new ids in a new family `versioned` (appended after `coordination`): the three bug fixes of AC-2..AC-4 as `_v2`
ids beside their unchanged originals, and the additive `harmony.chromaticism_weighted` (AC-5). The old code paths
(`analysis.cpp` baseline block, `metric_voice.cpp`) are not edited; the v2 melody ids reuse the baseline computation by
scoring each lead track alone on a one-lead copy of the song, so the per-lead formula is the old formula by
construction.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (analysis: `computeMetrics`, `melodySource`, `chordAt`-equivalent lookup, theory scales)

**Storage**: N/A

**Testing**: CTest `analysis.voice_pairs_tracks`, `analysis.closing_tonic_section`, `analysis.all_lead_tracks`,
`analysis.chromaticism_weighted` (mg_core_tests `research_metrics_check <case>`); guards `core.metrics_identity_w1`,
`cli.chart_bytes_mg3527`, `core.r6_metric_relation_declarations`, `mcp.r6_metrics_catalog_validity`

**Target Platform**: Windows x64 of record; Linux, macOS development

**Project Type**: library (metric registry)

**Performance Goals**: melody v2 costs one baseline computation per lead track (typically 1-3)

**Constraints**: Qt-free; deterministic; old ids byte-identical; no CHART family, lock rule or weight profile reads the
new ids

**Scale/Scope**: one new family file (shared with MG-2074), 12 registry entries, 12 relation rows, four test cases

## Constitution Check

- I. Native toolchains: pass. II. Deterministic core: pass (pure functions, track order fixed).
- III. Modular: new family; old families untouched. Pass.
- IV. Verified correctness: planted cases show the old failure (pairs swap, 0 against song key, merged line, count only)
  and the v2 fix. Pass.
- V. Proportionate verification: feature cases + identity + chart bytes. Pass.
- VI. Honest claims: v2 ids are descriptors; the CHART keeps its locked inputs (research ruling). Pass.
- VII. Provenance: original implementation. Pass.

Post-design re-check: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/2063-mg-2063-evaluation-metric-catalog-and-calibration-system-mea-22/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/versioned-metrics.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/analysis/metric_research.h          # + versionedSpecs / computeVersionedMetrics
src/analysis/metric_versioned.cpp       # new: 12 ids (+ MG-2074's accent v2)
src/analysis/metric_registry.cpp        # append + dispatch (family "versioned")
src/analysis/metric_relations_data.cpp  # rows copied from the old ids' rows (cells that cite MG-287's tests of the old id, mg287_tempo and mg287_vel, become their untested equivalents tick and vel0)
tests/analysis/research_metrics_check.cpp, tests/analysis/CMakeLists.txt
```

**Structure Decision**: existing layout.

## Complexity Tracking

None.
