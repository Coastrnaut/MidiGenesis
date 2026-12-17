# Implementation Plan: In-place re-pitch mode for voice-leading and search ops in chart-morph

**Branch**: `feat/mg-3643-seq-recurrence` (slot group) | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

New Qt-free module `src/generators/inplace_repitch.cpp` (header `include/midigenesis/generators/inplace_repitch.h`):
`repitchEditor(id)` names the 29 ops; `repitchInPlace(registry, id, notes, input, rng)` runs the op on the section as a
guide (register from the notes, widened to 12 semitones), maps each onset group's notes to guide pitches by rank
(single note: nearest guide pitch, ties lower), snaps to the key scale (ties lower), moves same-onset duplicates to the
nearest free scale pitch, trims an earlier same-pitch note at a later onset (reported as `repitch_trims`), and refuses
`edit.repitch` when the guide is empty or a same-onset group has no free scale pitch. Scope: 29 ops (spec FR-001). `performance_edit.cpp`: `editorFor`
returns a pitch-field adapter for these ids, `editorSource` reports `repitch`, `transform` dispatches, and
`editPerformance` checks that only pitches changed for these ids (the existing check forbids pitch changes for every
other editor). `chart_writer.cpp`: for these ids the section input carries the chart's chords. Tests: one Qt-free test
program (fields and key, replay, chart-morph on a synthetic funk chart with CLAV and ORGAN lanes, the clavinet no-op
probe). Contract rows: `catalog_verify_tool` `effectTable` adds one `in_place` row per op and the two clavinet no-op
rows. Snapshots regenerated with their tools.

## Technical Context

**Language/Version**: C++20, CMake presets, MSVC
**Primary Dependencies**: mg_core (generators, theory, mgl chart writer), mg_mcp only in the chart-morph test
**Testing**: CTest via mg_core_tests (catalog and mgl areas)
**Constraints**: Qt-free; deterministic; stable_sort; no change to any other editor's output (FR-010)
**Scale/Scope**: 29 ops, 2 synthetic lanes, 1 synthetic chart

## Constitution Check

I native C++ only PASS; II deterministic offline core PASS; III existing registry and adapter tables, no new surface
beyond accepting 29 ids PASS; IV note fields validated by the existing section checks PASS; V targeted tests plus
catalogue checks PASS; VI no quality claim, measured fields only PASS; VII synthetic fixtures, private repros never
committed PASS. Post-design: unchanged.

## Project Structure

```text
include/midigenesis/generators/inplace_repitch.h
src/generators/inplace_repitch.cpp
src/generators/performance_edit.cpp        # editorFor, editorSource, transform, editPerformance pitch rule
src/mgl/chart_writer.cpp                   # chords for repitch ids
tests/core_standalone/inplace_repitch_check.cpp
tests/catalog/CMakeLists.txt               # CTests catalog.mg3645_*
tests/tools/catalog_verify_tool.cpp        # in_place and clavinet rows in effectTable
tests/catalog/*.json, parameter-contracts.tsv, tests/resources/generated/**  # regenerated
```

## Complexity Tracking

None.
