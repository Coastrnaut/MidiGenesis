# Implementation Plan: MG-2029 Form inference

**Branch**: `feat/w1-misc-eval` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

A new read-only analysis `inferForm(const Composition&)` in `src/analysis/form_inference.cpp` with header
`include/midigenesis/analysis/form_inference.h`. Units are the song's sections (labels ignored) or 4-bar blocks. Each
unit's pitched onsets become a multiset of (onset slot on a 1/8-beat grid relative to the unit start, pitch); two units of
equal length are compared under every transposition -12..+12 by the F-measure of matched onsets; at least 0.8 is a
repeat; units with fewer than 4 onsets are never repeats. Letters are assigned in order of first appearance. A JSON form
of the reading is provided for later callers. No metric, catalog entry or CHART input is touched.

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core (Qt-free) · **Storage**: N/A
**Testing**: CTest `evaluation.form_inference` via `mg_core_tests form_inference_check` (tests/analysis)
**Target Platform**: Windows x64 of record; Linux/macOS dev · **Project Type**: library
**Performance Goals**: O(U^2 x 25 x onsets) per song; under a few ms for typical songs
**Constraints**: deterministic, read-only, Qt-free; no existing output changes
**Scale/Scope**: about 150 lines of code and a 250-line test

## Constitution Check

- II Deterministic, Qt-free core: pure function in mg_core. PASS
- III Modular: new module, no existing engine changed. PASS
- V Proportionate verification: one feature test with 50 planted fixtures plus three targeted cases. PASS
- VI Honest quality: a structural description, not a quality score; no claim beyond the planted fixtures. PASS
- VII No copied music: fixtures are generated from a fixed seed in the test. PASS
- CHART byte-identity (lead brief): no metric code touched. PASS

## Project Structure

```text
include/midigenesis/analysis/form_inference.h   # new
src/analysis/form_inference.cpp                 # new (globbed into mg_core)
tests/analysis/form_inference_check.cpp         # new
tests/analysis/CMakeLists.txt                   # registers evaluation.form_inference
```

## Complexity Tracking

None.
