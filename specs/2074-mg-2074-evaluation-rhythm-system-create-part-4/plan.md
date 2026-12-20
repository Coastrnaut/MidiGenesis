# Implementation Plan: Accent alignment with the bar's real beat grouping (MG-2074)

**Branch**: `feat/w1-metrics-research` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2074-mg-2074-evaluation-rhythm-system-create-part-4/spec.md`

## Summary

`rhythm.accent_alignment_v2` (version 2, family `versioned`, after MG-2063's ids) computes the old accent formula with
strong positions taken from each bar's beat grouping: the declared `analysis.grouping` song metadata when it fits the
bar, else a default grouping by metre. A helper that lists a bar's group starts is exposed in the internal header so
the planted test can check positions 1, 4 and 7 of a 3+3+2 bar. The old id is not edited.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (TimeMap meter map, song metadata)

**Storage**: N/A

**Testing**: CTest `backlog.cap_0477d.ac01_accent_metric_real_bar_grouping` (mg_core_tests `research_metrics_check
accent_grouping`); guards `core.metrics_identity_w1`, `cli.chart_bytes_mg3527`

**Target Platform**: Windows x64 of record; Linux, macOS development

**Project Type**: library

**Performance Goals**: O(notes) after one meter lookup per onset

**Constraints**: Qt-free; deterministic; malformed metadata ignored, never an error; old id byte-identical

**Scale/Scope**: one function plus a grouping helper in the shared versioned family file; one relation row; one test case

## Constitution Check

- I-III: C++ only, pure functions, new family entry. Pass.
- IV: planted 3+3+2 case with the exact strong positions; 4/4 equality case. Pass.
- V: feature case + identity + chart bytes. Pass.
- VI: descriptor; CHART keeps the old id (research ruling). Pass.
- VII: original implementation. Pass.

Post-design re-check: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/2074-mg-2074-evaluation-rhythm-system-create-part-4/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/accent-alignment-v2.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/analysis/metric_research.h          # + barGroupStarts(c, bar) helper
src/analysis/metric_versioned.cpp       # + rhythm.accent_alignment_v2
src/analysis/metric_relations_data.cpp  # row copied from rhythm.accent_alignment (mg287_tempo becomes tick; the formula-level velocity direction stays)
tests/analysis/research_metrics_check.cpp, tests/analysis/CMakeLists.txt
```

**Structure Decision**: existing layout.

## Complexity Tracking

None.
