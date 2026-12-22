# Implementation Plan: MG-3073 tonic ending, kept bars and pivot chord asserted

**Branch**: `feat/r7-g056-evaluation` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3073-mg-3073-additions-mg-206-eng/spec.md`

## Summary

Add three test slots to the passed MG-206 harmony-specialist test: `candidatesEndOnTonic`, `keptBarsHaveOwnReasons`
and `modulationPivotChord`. No product code changes.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: Qt 6 Test (test only); `mg_core` harmony specialist (`orch::planProgressions`,
`orch::modulationProposal`), `theory::parseChordSymbol` and `theory::findScale` for the independent oracles

**Storage**: N/A

**Testing**: QtTest slots in `tests/unit/test_orch_harmony.cpp`, runner `mg_qt_tests`, CTest `test_orch_harmony`
(unchanged name)

**Target Platform**: Windows x64 (record), Linux and macOS CI

**Project Type**: desktop application with a Qt-free core library

**Performance Goals**: each slot under a second

**Constraints**: offline; default seed; fixture file unchanged (planted plan inline)

**Scale/Scope**: three slots, about 120 lines

## Constitution Check

- I Native toolchains: Ninja agent preset. PASS
- II Local-first, deterministic: offline, default seed. PASS
- III Modular engines: none touched. PASS
- IV MIDI correctness: dry run of each transaction on a private copy with `lockViolations`. PASS
- V Proportionate verification: three planted faults. PASS
- VI Honest quality: no quality claim. PASS
- VII Provenance/licence: original planted harmony. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3073-mg-3073-additions-mg-206-eng/
├── plan.md
├── research.md
├── quickstart.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tests/unit/test_orch_harmony.cpp                     # three new slots
src/orchestration/specialists/harmony_specialist.cpp # read only
```

**Structure Decision**: extend the existing MG-206 test file; the MG-206 spec folder is gated and stays unchanged.

## Complexity Tracking

None.
