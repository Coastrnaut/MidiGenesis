# Implementation Plan: MG-2503 Extends MG-441 Energy curve (part 1 of 2)

**Branch**: `feat/r7-g059-evaluation` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A read-only section transition report in mg_core `arrange`, built on the MG-441 `buildEnergyCurve` (per-bar measured
values and section targets) and the analysis melody line: boundary matching with a contradiction mark (AC-1, AC-7),
per-section shape classification and the "average hides" mark (AC-1, AC-5), the arrival harmony of each section (AC-6)
and the proxy statement (AC-4). The MG-441 header, source, note and tests are untouched; no CLI, schema, registry row or
golden changes. One check program proves each AC and catches a planted MG-441-reverted report per AC.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core only (arrange + analysis); no new dependency

**Storage**: N/A

**Testing**: CTest through `mg_core_tests` (backlog.r8_230.ac01/ac04/ac05/ac06/ac07 and their _planted twins)

**Target Platform**: Windows x64 (record), Linux and macOS (development)

**Project Type**: library

**Performance Goals**: one pass over bars and sections; linear in notes for the arrival search

**Constraints**: Qt-free, offline, deterministic; MG-441 output byte-identical

**Scale/Scope**: one header, one source, one check program, one CMake block

## Constitution Check

- I Native toolchains: plain C++20. PASS
- II Offline deterministic core: Qt-free, no network, no randomness. PASS
- III Modular engines: read-only report; no generator change. PASS
- IV MIDI correctness: no MIDI writing. PASS
- V Proportionate verification: targeted tests with planted faults. PASS
- VI Honest quality: directions, shapes and a proxy statement; thresholds are reporting conventions, not quality claims. PASS
- VII Provenance/privacy/license: no data. PASS

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/arrange/energy_transitions.h        # new
src/arrange/energy_transitions.cpp                       # new (arrange module glob)
tests/core_standalone/mg2503_energy_transitions_check.cpp  # new
tests/arrangement.cmake                                  # one appended block
```

**Structure Decision**: a new header beside `energy_curve.h`, so the MG-441 contract and files stay unchanged.

## Complexity Tracking

None.
