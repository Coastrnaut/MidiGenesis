# Implementation Plan: Engine control-response report

**Branch**: `platform/macos-arm64` (macOS music lane) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

A new core unit `src/generators/control_response.cpp` with header `include/midigenesis/generators/control_response.h`
(picked up by the existing `src/generators` glob): `controlResponse` (AC-1, AC-2, AC-3, AC-6) and
`chordResponsiveness` (AC-5). AC-4: `counterpointRules` beside the MG-029 search in
`src/theory/voice_counterpoint_instruments.cpp` (declared in `include/midigenesis/theory/theory.h`), reusing
`checkFirstSpecies` for the hard rules. One core test, written and compiled, not run.

## Technical Context

C++20, `mg_core`. Test `control_response_check`; six CTest names, one per AC, all running the same program with a
section argument (`ac1`..`ac6`), registered in `tests/generators/CMakeLists.txt`.

## Constitution Check

| Principle | Status |
|---|---|
| I-III | Pass (new functions, no engine changed) |
| IV. MIDI correctness | Pass (reads notes only) |
| V. Test-first | Deviation by owner direction (written, not run) |
| VI. Honest claims | Pass: a failed setting is reported, never hidden |
| VII. Provenance | Pass |

## Requests

- CLI (`studio describe`/`generate --probe`) and GUI generator browser: show the report.
- Lead: audit rows for the six tests.
