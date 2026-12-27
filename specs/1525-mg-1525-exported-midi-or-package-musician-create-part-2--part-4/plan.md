# Implementation Plan: MG-1525 the export drop report lists each difference under its own file

**Branch**: `feat/r7-g092-export` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A proof over the existing report (MG-648, MG-2614): one planted song is exported as a bundle into a temp folder; the test
reads export_report.json and the written MIDI files and applies the per-file rules of the spec; a relabelled copy of
one item must fail the same rules. Product code changes only if the proof finds an item under the wrong file.

## Technical Context

**Language/Version**: C++20 (MSVC, warnings as errors)
**Primary Dependencies**: mg_core (export, midi); no Qt, no network
**Storage**: a bundle in the system temp folder, removed after the test; no audio (renderAudio off)
**Testing**: CTest `backlog.cap_0173.ac04_drop_report_per_file`, driver `tests/core_standalone/mg1525_drop_report_check.cpp`
**Target Platform**: Windows x64 (Linux/macOS build the same code)
**Project Type**: library (mg_core)
**Performance Goals**: one bundle export of a 2-bar song
**Constraints**: exported bytes and the report format unchanged
**Scale/Scope**: one test, one planted fault

## Constitution Check

- Qt-free core, offline: mg_core only, no provider. PASS
- Byte-identical MIDI and preserved hashes: no product change. PASS
- Spec Kit workflow: this folder. PASS

## Project Structure

```text
tests/core_standalone/mg1525_drop_report_check.cpp   new
tests/core/CMakeLists.txt                            test registration
tests/governance/gate_core_step/core-step-dropped-tests.tsv   one row (core test dropped by the gate's core filter)
tests/r6/end_user_paths/honesty-reasons.json         one entry (PASS_REGULAR_EXPRESSION, new driver program)
```

**Structure Decision**: a core test program like the other backlog.cap_0173 tests; it reads the files the bundle wrote, so
it checks what the musician gets, not an in-memory copy.

## Complexity Tracking

None.

## Post-design Constitution Check

Re-checked after research.md, data-model.md and the contract: PASS.
