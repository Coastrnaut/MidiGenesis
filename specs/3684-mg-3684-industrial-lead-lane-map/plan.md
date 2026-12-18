# Implementation Plan: Per-song lead-lane map for the industrial titles (MG-3684)

**Branch**: `feat/mg-3684-3685-industrial` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3684-mg-3684-industrial-lead-lane-map/spec.md`

## Summary

Pin a 200-row industrial lead-lane map (title, lane, source sha256, reason) as a manifest resource embedded in mg_core;
add a Qt-free reader and lookup; let `studio chart analyze` take `--lead-title NNN` (industrial only) and report a
`lead_map` section, scoring the melody terms on the mapped lane or reporting them unknown for unknown/absent titles;
let accept.py resolve contract lead `map` from the same file after checking its manifest sha256.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang); Python 3.12 for accept.py (`python -I`)
**Primary Dependencies**: mg_core (chart analysis, core sha256, the embedded resource table of MG-3654)
**Storage**: one tracked TSV under resources/, embedded at build time from resources/MANIFEST.json
**Testing**: core test of the reader and lookup (planted maps), a CLI CTest for `--lead-title`, an accept.py unit test
for lead `map`, the resource manifest checks at configure time
**Target Platform**: Windows x64 of record; Linux and macOS development builds
**Project Type**: desktop application with CLI and core library
**Performance Goals**: the lookup is a scan of 200 rows; no measurable cost
**Constraints**: mg_core links no Qt or network; reports without a title unchanged byte for byte; no private chart text
committed
**Scale/Scope**: 1 resource + manifest row, 1 CMake kind, 1 core header/source pair, chart analysis option, studio CLI
param, accept.py, tests

## Constitution Check

- I Native toolchains: C++/CMake; Python only in scripts/experiments. PASS
- II Local-first deterministic core: embedded data, no files read by the core for the map, deterministic output. PASS
- V Proportionate verification: planted maps and synthetic charts; equality of title vs lane analysis. PASS
- VI Honest quality: unknown titles reported unscored, no fallback lane; the coverage clause reading is recorded. PASS
- VII Provenance and privacy: each entry carries its O chart's sha256; the map's sha256 is in the manifest and every
  report; Music's charts are never committed. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3684-mg-3684-industrial-lead-lane-map/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/lead-map.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
resources/factory/industrial/lead-lanes.tsv       # the pinned map (new)
resources/MANIFEST.json                           # row factory.leadmap (new kind), embed, mg_core
cmake/MidiGenesisResources.cmake                  # kind factory.leadmap routed to the embedded text table
include/midigenesis/analysis/lead_map.h           # reader, lookup, embedded industrial map (new)
src/analysis/lead_map.cpp                         # (new)
src/analysis/chart_analysis.cpp                   # option lead_title -> lead_map section
src/cli/studio/studio_chart.cpp                   # --lead-title param + catalog schema
scripts/experiments/review/accept.py              # contract lead "map"
tests/analysis/lead_map_check.cpp, tests/cli/chart_lead_title.cmake, scripts/experiments/review/tests/accept_test.py
```

**Structure Decision**: the reader lives in analysis (beside chart analysis, its only product consumer). The embedded
bytes come from the existing MG-3654 embedded text table (one generated source, looked up by manifest id).

## Complexity Tracking

None.
