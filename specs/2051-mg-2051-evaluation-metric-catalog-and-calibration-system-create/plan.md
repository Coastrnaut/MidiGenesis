# Implementation Plan: Coordination, overlap, late-song surprise and hierarchy depth descriptors (MG-2051)

**Branch**: `feat/w1-metrics-research` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2051-mg-2051-evaluation-metric-catalog-and-calibration-system-create/spec.md`

## Summary

Four catalogue descriptors with research's formulas, in a new family `coordination` appended after
`relative_register` (MG-1485): `texture.onset_alignment_excess`, `texture.pitch_range_overlap`,
`melody.late_song_surprise` and `form.hierarchy_depth`. The last two are "doubt" descriptors (undeclared relation cells
with doubt reasons; cards say so). No existing value, CHART path or weight profile changes.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: mg_core only (analysis; `melodyNotes` for the lead line, the TimeMap for bars); no Qt

**Storage**: N/A

**Testing**: CTest `core.coordination_onset_alignment`, `core.coordination_range_overlap`,
`core.coordination_late_surprise`, `core.coordination_hierarchy_depth` (mg_core_tests `research_metrics_check <case>`);
guards `core.metrics_identity_w1`, `cli.chart_bytes_mg3527`, `core.r6_metric_relation_declarations`,
`mcp.r6_metrics_catalog_validity`

**Target Platform**: Windows x64 of record; Linux and macOS development platforms

**Project Type**: library (metric registry)

**Performance Goals**: onset alignment O(pairs x n x onsets log onsets) with n bars (bounded: at most 16 parts and 4096
bars considered; beyond, unknown with a reason); PPM O(events x 4) with map contexts; hierarchy depth O(5 x blocks^2 x
block notes)

**Constraints**: Qt-free; deterministic (no random numbers, fixed iteration order); seam-frozen files untouched

**Scale/Scope**: one new family file, registry hook, relation rows and two reasons, cases in the shared test program

## Constitution Check

- I. Native toolchains: C++/CMake. Pass.
- II. Local-first, deterministic: no corpus, no model download, no randomness (the reference uses all circular bar
  shifts). Pass.
- III. Modular engines: new family only. Pass.
- IV. Verified MIDI correctness: planted known answers per id (AC-2 cases). Pass.
- V. Proportionate verification: feature cases + identity + chart bytes. Pass.
- VI. Honest claims: descriptors; surprise and depth registered "doubt"; no neural model (constitution: no
  specialized neural music models). Pass.
- VII. Provenance: formulas from research's ruling; PPM after Pearce 2005 / Pearce & Wiggins 2012 (concept only,
  original implementation). Pass.

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/2051-mg-2051-evaluation-metric-catalog-and-calibration-system-create/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/coordination-metrics.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/analysis/metric_research.h          # + coordinationSpecs / computeCoordinationMetrics
src/analysis/metric_coordination.cpp    # new: the four ids
src/analysis/metric_registry.cpp        # append + dispatch (family "coordination")
src/analysis/metric_relations_data.cpp  # four rows, reasons b_shiftref, ppm_doubt_t, hier_doubt_t, b_quarter
tests/analysis/research_metrics_check.cpp, tests/analysis/CMakeLists.txt
```

**Structure Decision**: existing layout; one new family file.

## Complexity Tracking

None.
