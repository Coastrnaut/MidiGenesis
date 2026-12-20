# Implementation Plan: Octave-band metrics counted from the lowest sounding note (MG-1485)

**Branch**: `feat/w1-metrics-research` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1485-mg-1485-evaluation-metric-catalog-and-calibration-musici-part-2/spec.md`

## Summary

Two new catalogue descriptors, `pitch.relative_register_shift_jsd` and `texture.relative_register_occupancy`, repeat the
constructions of the two seam-frozen octave-band metrics with bands counted from the song's lowest pitched note L. They
live in a new family `relative_register` in a new source file, declared in a new internal header shared by the
metric group, appended to the registry after the literature family. Their transpose relation cell is invariant
("within range, pitched lanes") and cites the planted metamorphic test; the old ids are untouched.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: mg_core only (analysis); no Qt

**Storage**: N/A

**Testing**: CTest `core.relative_register_known`, `core.relative_register_metamorphic` (mg_core_tests
`research_metrics_check <case>`), `core.metrics_identity_w1`, `cli.chart_bytes_mg3527`, the relation and catalogue
checks `core.r6_metric_relation_declarations` and `mcp.r6_metrics_catalog_validity`

**Target Platform**: Windows x64 of record; Linux and macOS development platforms

**Project Type**: library (metric registry) + its CLI/MCP readers (unchanged code)

**Performance Goals**: O(notes log notes) per song, like the two old metrics

**Constraints**: Qt-free core; deterministic; seam-frozen `metric_pitch.cpp`, `metric_texture.cpp` bodies and
`metric_families.h` byte-identical; no CHART path, chart2/lock or weight profile touched

**Scale/Scope**: one new source file, one new internal header (shared with MG-2051/2063/2074), two registry lines, two
relation rows plus one reason, one test program (shared), README/engines metric count

## Constitution Check

- I. Native toolchains: C++ and CMake only. Pass.
- II. Local-first, deterministic core: pure functions of the score, no I/O. Pass.
- III. Modular engines: a new family file; existing families untouched. Pass.
- IV. Verified MIDI correctness: known-answer planted songs and the metamorphic test on real chart fixtures. Pass.
- V. Proportionate verification: feature tests, the identity test and the chart byte test. Pass.
- VI. Honest quality claims: descriptors, not quality scores; invariance claimed only where the cited test shows it,
  and the clipping case is reported. Pass.
- VII. Provenance and license: original implementation; fixtures are repository fixtures and planted songs. Pass.

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/1485-mg-1485-evaluation-metric-catalog-and-calibration-musici-part-2/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/relative-register-metrics.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/analysis/metric_research.h              # new internal header: relativeRegisterSpecs/compute... (+ later families)
src/analysis/metric_relative_register.cpp   # new: the two ids
src/analysis/metric_registry.cpp            # append specs, dispatch in computeExtendedMetrics and computeFamilyMetrics
src/analysis/metric_relations_data.cpp      # reason relband_t (invariant, cites the test) and two rows
tests/analysis/research_metrics_check.cpp   # cases relative_known, relative_metamorphic (shared program)
tests/analysis/CMakeLists.txt               # registrations
README.md, docs/guides/engines.md           # metric count
```

**Structure Decision**: existing single-project layout; one new family file and one internal header.

## Complexity Tracking

None.
