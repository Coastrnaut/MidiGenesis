# Implementation Plan: Harmonicity dial on the melody generator

**Branch**: `feat/g015-evaluation` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1477-mg-1477-evaluation-melody-and-motif-musician-interact-part-2/spec.md`

## Summary

The dial exists in code (commit 1ff08e86cf, compile-only batch): `chord_tone_weighted` (src/generators/catalog.cpp)
declares the opt-in parameter `harmonicity` (1..16, default 4) and uses it as the chord-tone weight; the program
`tests/core_standalone/harmonicity_dial_check.cpp` is registered as `core.melody.harmonicity_dial`; the catalog
metadata/parameter-contract fixtures list it. This plan verifies that code against the spec, builds and runs the test
(it was never run), and fixes anything the run shows.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (generator registry, analysis::computeMetrics)

**Storage**: none

**Testing**: `core.melody.harmonicity_dial` (program harmonicity_dial_check); catalog fixture tests that list engine parameters (`catalog.*`)

**Target Platform**: Windows x64 of record

**Project Type**: native library

**Performance Goals**: unchanged

**Constraints**: default output identical (dial absent = 4); metric definition unchanged; Qt-free

**Scale/Scope**: verification of one engine parameter and its test

## Constitution Check

- I. Native C++/CMake. PASS
- II. Offline, deterministic, Qt-free. PASS
- III. Modular engines: one engine parameter, opt-in. PASS
- IV. MIDI correctness: default output equality is tested. PASS
- V. Proportionate verification: the existing focused test is now run. PASS
- VI. Honest claims: the direction is measured on five seeds; no quality claim. PASS
- VII. Provenance: unchanged. PASS

Post-design: PASS.

## Project Structure

```text
src/generators/catalog.cpp                       # chord_tone_weighted + harmonicity (exists)
tests/core_standalone/harmonicity_dial_check.cpp # exists
tests/generators/CMakeLists.txt                  # registration (exists)
tests/catalog/{metadata.json,metadata-baseline.json,parameter-contracts.tsv}  # list the parameter (exist)
```

**Structure Decision**: no new files; verify and run.

## Complexity Tracking

No violations.
