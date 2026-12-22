# Implementation Plan: MG-3075 static-harmony finding and commentary limit asserted

**Branch**: `feat/r7-g056-evaluation` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3075-mg-3075-additions-mg-204-eng/spec.md`

## Summary

Add test cases to the passed MG-204 theorist test that assert the `theory.static_harmony` finding (fixture at limits
1, 2 and 8; an inline planted 9-bar and 8-bar hold) and the 600-byte commentary limit (a scripted mock answer of 600
and 601 bytes). No product code changes.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: Qt 6 Test (test only); `mg_core` (the reviewed code stays Qt-free)

**Storage**: N/A

**Testing**: QtTest case slots in `tests/unit/test_orch_theorist.cpp`, runner `mg_qt_tests`, CTest name
`test_orch_theorist` (unchanged; no new CTest name, so no gate core-step or honesty list rows)

**Target Platform**: Windows x64 (record), Linux and macOS CI

**Project Type**: desktop application with a Qt-free core library

**Performance Goals**: the test stays well under a second

**Constraints**: mock provider only (`ai::ScriptedModelProvider`); no fixture, golden or metric change

**Scale/Scope**: two new test slots, about 80 lines

## Constitution Check

- I Native toolchains: built with the Ninja agent preset; no new tool. PASS
- II Local-first, deterministic core: no product change; the scripted mock makes no connection. PASS
- III Modular engines: none touched. PASS
- IV Verified MIDI correctness: bars recomputed from chord ticks as the existing cases do. PASS
- V Proportionate verification: targeted test plus two planted faults (check removed, limit removed). PASS
- VI Honest quality: the mock provenance is asserted as mock; no claim of a real model. PASS
- VII Provenance, privacy, license: original planted MGL only; no copied music. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3075-mg-3075-additions-mg-204-eng/
├── plan.md
├── research.md
├── quickstart.md
├── checklists/
└── tasks.md   (from /speckit-tasks)
```

### Source Code (repository root)

```text
tests/unit/test_orch_theorist.cpp   # two new slots: staticHarmonyFinding, commentaryLengthLimit
src/orchestration/specialists/theorist.cpp   # read only (the code under test)
```

**Structure Decision**: extend the existing MG-204 test file; MG-204's spec folder is gated and stays unchanged.

## Complexity Tracking

None.
