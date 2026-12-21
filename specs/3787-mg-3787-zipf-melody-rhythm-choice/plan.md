# Implementation Plan: Zipf melody rhythm choice

**Branch**: `feat/g-engines-2` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

The `zipf_melody` registration in src/generators/catalog.cpp gains the opt-in whole-number parameter `rhythm`
(0..2, default 0; `ParamSpec{..., integer = true, optIn = true}`). The engine draws its 64 degrees exactly as today;
rhythm 0 passes the fixed `{240}` duration list (today's output), rhythm 1 then draws 64 note values with
`zipf(5, 1.0, rng)` over the ranked values {beat/2, beat, beat/4, 3*beat/2, 2*beat} (beat of the start bar), rhythm 2
passes {beat, beat/2}. `fromDegrees` plays them in turn. The unit ("choice (0 steady eighths, 1 Zipf values, 2
long-short)") goes into `unitsByName` in src/generators/catalog_units.inc and the declared control effects (count,
duration, onset, pitch, velocity: longer values also mean fewer notes) into `controlEffectsByParam`. Catalogue snapshots are regenerated
by their own tools: tests/catalog/metadata.json (`catalog_metadata_tool metadata-write`),
tests/catalog/parameter-contracts.tsv (`catalog_verify_tool params - ROOT --write`),
tests/catalog/verification-matrix.json (`catalog_verify_tool matrix ROOT --write`) and
tests/resources/generated/reference/catalog/strategies.md (`catalog_tool fixtures ROOT`, fixtures.json unchanged).
Contract: [contracts/rhythm-choice.md](contracts/rhythm-choice.md).

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: `mg_core` generator registry | **Storage**: committed catalogue
snapshots | **Testing**: `zipf_rhythm_check` (CTest `backlog.cap_0504.ac03_zipf_melody_rhythm_choice`,
tests/generators/CMakeLists.txt, pass text `zipf_rhythm_check: OK`, timeout 300); catalogue checks
`catalog.f10_metadata`, `catalog.f08_params`, `catalog.f09_matrix`, `catalog.integration` | **Target Platform**:
Windows x64 of record, Linux and macOS dev | **Project Type**: library | **Constraints**: default output byte-identical,
Qt-free, deterministic | **Scale/Scope**: one engine

## Constitution Check

| Principle | Status |
|---|---|
| I. Native toolchains | Pass |
| II. Local-first, deterministic core | Pass |
| III. Modular engines | Pass: an opt-in parameter, default output and version unchanged |
| IV. MIDI correctness | Pass: notes stay inside the span (fromDegrees cuts the last note) |
| V. Proportionate verification | Pass: one check plus the catalogue snapshot checks |
| VI. Honest claims | Pass: the histogram difference is measured, not assumed |
| VII. Provenance | Pass: Zipf's law reference unchanged |

Post-design re-check: Pass.

## Project Structure

```text
src/generators/catalog.cpp                                 rhythm parameter and durations
src/generators/catalog_units.inc                           unit (and control effects)
tests/core_standalone/zipf_rhythm_check.cpp                new check
tests/generators/CMakeLists.txt                            registration
tests/governance/gate_core_step/core-step-dropped-tests.tsv   one row
tests/catalog/metadata.json, parameter-contracts.tsv, verification-matrix.json   regenerated
tests/resources/generated/reference/catalog/strategies.md   regenerated
```

## Complexity Tracking

None.
