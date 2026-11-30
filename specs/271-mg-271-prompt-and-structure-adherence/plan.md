# Implementation Plan: MG-271 Prompt and structure adherence

**Branch**: `worktree-agent-ae7e36af59a69472a` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `include/midigenesis/analysis/structure_adherence.h` and Qt-free `src/analysis/structure_adherence.cpp`:
typed `StructureRequest` (ordered `SectionRequest`s + song constraints + tolerance), `evaluateStructureAdherence`
returning `StructureAdherenceReport` items with constraint id, hard/soft category, requested/actual text,
satisfied flag and an exact `AdherenceRegion` (section, bars, ticks, track, note ids), hard/soft violation
counts and the MG-084 weighted score; converters `structureRequestFromPlan(SongPlan)` and
`structureRequestFromCompose(ComposeRequest)`. MG-084 `promptAdherence` is untouched. `metric_tool adherence
<fixture>` prints a fixed request and the report for the oracle.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Python 3 stdlib oracle

**Primary Dependencies**: mg_core only (`Composition`, `TimeMap`, `estimateKey` from analysis.h, `ai::SongPlan`, `gen::ComposeRequest`, `gen::composeSong` in tests)

**Storage**: none

**Testing**: QtTest `test_structure_adherence`; `oracle.metric_families` (adherence section); `core.metric_baseline`; `benchmark.round1_baseline`; existing MG-084 tests unchanged

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: O(notes x sections) plus one key estimate per section; reference song < 1 s Debug

**Constraints**: read-only; deterministic; no prompt text parsing; no evaluation prompt sets read; baseline byte-identical

**Scale/Scope**: new API; 0 registry metrics

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass |
| III Modular engines | Pass: separate analysis unit; analysis -> ai/generators headers are core-internal (already used by analysis.h) |
| IV MIDI correctness | Not affected |
| V Test-first | Pass: red build to `.autonomy/evidence/MG-271/red-phase-build.log` |
| VI Honest quality | Pass: adherence to the user's own request, no quality claim; soft items are preferences |
| VII Provenance | Pass: synthetic fixtures; Krumhansl & Kessler 1982 / Temperley 1999 for the existing key estimate (concepts) |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/analysis/structure_adherence.h  # new
src/analysis/structure_adherence.cpp                # new
tests/unit/test_structure_adherence.cpp             # new: planted violations, satisfied piece, plan/compose conversion, exclusions, errors
tests/tools/metric_tool.cpp                         # + `adherence <fixture>` (additive)
tests/oracles/metric_family_oracle.py               # + adherence section
docs/metrics/round2-families.md                     # + section
```

## Complexity Tracking

None.
