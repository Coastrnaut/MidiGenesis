# Implementation Plan: MG-2313 silent and clipped tracks, labelled loudness-matched A/B

**Branch**: `feat/r7-g057-evaluation` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free unit `include/midigenesis/export/audio_eval.h` / `src/export/audio_eval.cpp` (namespace `mg::audio`) on
top of the passed MG-092 renderer: `trackRenderReport(song, options)` renders each unmuted track alone (a copy with the
other tracks muted and solo cleared) and classifies it; `trackRenderReportText` gives the lines and summary;
`matchLoudnessAB(a, labelA, b, labelB)` lowers the louder buffer to the quieter one's RMS. `render` and `describe` are
not touched.

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core (export module) · **Storage**: none
**Testing**: CTest; program `mg2313_audio_eval_check` (backlog.r8_040.ac01, ac02) with synthetic songs and buffers
**Target Platform**: Windows x64 (Linux/macOS dev unaffected) · **Project Type**: library + tests
**Performance Goals**: one render per unmuted track (tracks x song length); fixtures are 2 bars
**Constraints**: no listening claim; render/describe byte-identical; no metric registry change; no Qt
**Scale/Scope**: ~140 lines product, ~180 lines test

## Constitution Check

- Qt-free core: export module, STL only. PASS
- Honest claims: wording states labelled, not blind, no quality judgement. PASS
- Determinism: render is deterministic; matching is arithmetic. PASS
- Spec Kit for MG ids: this folder. PASS

## Project Structure

```text
include/midigenesis/export/audio_eval.h        new
src/export/audio_eval.cpp                      new
tests/core_standalone/mg2313_audio_eval_check.cpp   new
tests/core/CMakeLists.txt                      registrations backlog.r8_040.ac01, ac02
tests/governance/gate_core_step/core-step-dropped-tests.tsv   rows if dropped (shared)
```
