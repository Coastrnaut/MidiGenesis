# Implementation Plan: Originality screen with approved references and measured error rates (MG-3807)

**Branch**: `feat/g-originality-2` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

The report of the screen gains two additive parts: every entry of `sources` names its version and approval, and a block
`error_rates` states the false hits and misses of the mode that ran. The counts are constants beside the detector
version. A test builds 260 planted synthetic pairs, screens them and compares the counts.

## Technical Context

**Language**: C++20 in mg_core. **Dependencies**: none new.
**Files**: `include/midigenesis/analysis/originality_error_rates.h`, `src/analysis/originality_error_rates.cpp` (counts and
JSON), `src/analysis/originality_screen.cpp` (sources, block), `src/cli/studio/studio_screen.cpp` (list fields, output
schema, text). The tool `score.screen` passes the new report on; its input is unchanged.
**Tests**: `tests/core_standalone/originality_error_rates_check.cpp` (pairs and three cases).
**Performance**: a screen gets no slower; the measurement test stays under two minutes.
**Scale**: 260 pairs, three modes.

## Constitution Check

- **I. Native toolchains**: C++20 and CMake; the pairs come from whole-number arithmetic, so every platform builds the
  same ones. PASS.
- **II. Local-first, offline, deterministic core**: no Qt, no network. PASS.
- **III. Modular engines**: the MG-085 engine and its approval rule are used unchanged. PASS.
- **IV. Verified MIDI correctness**: no song is changed. PASS.
- **V. Proportionate, honest verification**: each test fails with its rule removed; the counts are measured, not set. PASS.
- **VI. Honest quality, no unsupported claims**: the block says that the pairs are planted and synthetic and that the
  rates are not rates for real music. PASS.
- **VII. Provenance, privacy and licence**: only approved references; the report holds no notes of a reference. PASS.

Checked again after the design: no change.

## Project Structure

```text
include/midigenesis/analysis/originality_error_rates.h
src/analysis/originality_error_rates.cpp
tests/core_standalone/originality_error_rates_check.cpp
tests/originality_error_rates.cmake
```

## Changed outputs

The new fields appear in the reports of all modes, as the acceptance asks. `tests/fixtures/r6_screen/golden_screen.json`
gets them and nothing else. No music, MIDI or profile golden changes.
