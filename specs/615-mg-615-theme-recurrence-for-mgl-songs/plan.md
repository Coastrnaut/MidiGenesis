# Implementation Plan: Theme recurrence for MGL songs

**Branch**: `feat/mg-615-theme-recurrence` | **Date**: 2026-12-02 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/615-mg-615-theme-recurrence-for-mgl-songs/spec.md`

## Summary

The MGL compiler tiles THEME/PHRASE material into tracks but never records the material as a project motif nor tags the
produced notes, so `longform.theme_recurrence` cannot see written hooks (research EP-3). The compiler will register each
played theme/phrase as a `MotifDef` (id = name) and tag every tiled note with `Note::motifId`; the metric will pick the
main theme as the motif heard in the most sections and report unknown when no note is tagged.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX, CMake presets

**Primary Dependencies**: none new (mg_core only: mgl compiler, analysis, theory)

**Storage**: existing score JSON fields `motifs[]` and per-note `motifId` (project files, workspace revisions); no schema change

**Testing**: Qt Test unit suites (`test_mgl_compiler`, `test_analysis`), core standalone check (`mgl_check`), metric_tool baseline/catalog checks, corpus MIDI hash test

**Target Platform**: Windows x64

**Project Type**: desktop app + Qt-free core library

**Performance Goals**: bounded cost per spec NFR-003 (O(notes) tagging, O(themes) registration, metric at most
motifs x sections x notes); existing tests pass within unchanged CTest timeouts; no wall-clock benchmark claimed

**Constraints**: Qt-free and network-free core; deterministic compile; MIDI bytes unchanged

**Scale/Scope**: 2 source files changed (compiler.cpp, analysis.cpp), 1 registry text, regenerated metric docs, tests

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: C++20/MSVC/CMake only |
| II Local-first, offline, deterministic core | Pass: core-only change, deterministic order (track order, then section order) |
| III Modular engines | Pass: engines untouched; their notes stay untagged |
| IV Verified MIDI correctness | Pass: MIDI export ignores motifs; corpus MIDI hashes asserted unchanged |
| V Test-first evidence | Pass: red-phase log before implementation in `.autonomy/evidence/MG-615/` |
| VI Honest measurable quality | Pass: fixes a false 0; unknown with reason instead |
| VII Provenance/license | Pass: motif provenance names the MGL source theme; no copied material |
| Studio 2.0 durable workspace | Pass: compile output flows through existing workspace commits unchanged |

Post-design re-check: unchanged, all pass. No complexity violations.

## Project Structure

### Documentation (this feature)

```text
specs/615-mg-615-theme-recurrence-for-mgl-songs/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/theme-recurrence.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/mgl/compiler.cpp            # register played themes/phrases as MotifDef, tag tiled notes
src/analysis/analysis.cpp       # main-theme rule, unknown when nothing tagged
src/analysis/metric_registry.cpp# definition text of longform.theme_recurrence
docs/metrics/metric-catalog.md, docs/metrics/metric-registry.json  # regenerated (metric_tool write-docs)
tests/unit/test_mgl_compiler.cpp, tests/unit/test_analysis.cpp      # new tests (Qt test suites)
tests/core_standalone/mgl_check.cpp                                 # core-only proof of the corpus acceptance
```

**Structure Decision**: existing single-repo layout; changes stay in `src/mgl` (compile path only, no grammar/parser
edits, to avoid conflicts with MG-619/MG-621) and `src/analysis`.

## Complexity Tracking

None.
