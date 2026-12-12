# Implementation Plan: Run record keeps every turn's diagnostics

**Branch**: `feat/mg-1258-1280-plan` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1255-mg-1255-run-record-keeps-every-turn-s-diagnostics/spec.md`

## Summary

In `generateRealArm` (src/evolution/comparative_benchmark.cpp) every plan answer the model gives (the first answer and
each repair answer) is checked by the strict local check. The check now keeps up to 100 error diagnostics and the total
count; the repair message keeps its first 20 as today. Each checked answer appends a `TurnRecord` {turn, kind
first|repair, accepted, diagnostics, diagnostic_count} to `Cell::turns`. `reportToJson` writes `turns` for model-arm
cells only when non-empty, and the report reader restores it (absent: empty). Offline cells and their bytes are
unchanged; the run file line of real_validation uses the same writer, so it carries the turns too.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (evolution comparative benchmark, mgl compile, ai provider interface)

**Storage**: benchmark report JSON (`cells[]`), per-cell run lines written through `reportToJson`

**Testing**: new core test `core.bench_cell_turn_diagnostics` (mg_core_tests, ScriptedModelProvider mock);
regression `test_comparative_real_arms`, the benchmark report tests and golden report hashes

**Target Platform**: Windows x64 (of record), Linux/macOS development

**Project Type**: library (benchmark harness)

**Performance Goals**: no change (diagnostics already computed)

**Constraints**: Qt-free core; offline; offline-arm report bytes unchanged; repair message unchanged

**Scale/Scope**: comparative_benchmark.h (Cell field + TurnRecord), comparative_benchmark.cpp (loop, writer, reader),
1 test program

## Constitution Check

- II Offline deterministic core: PASS (mock provider; no network; offline arms byte-identical).
- IV Verified correctness / preserve fixture hashes: PASS (new key only on model-arm cells with turns).
- V Test-first: PASS (planted: repaired cell must hold the first answer's diagnostics; fails today).
- VI Honest quality: PASS (records what the model got wrong instead of only the final state).
- VII Privacy: PASS (diagnostics are compiler messages about the plan text; no transcript, no credentials).

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1255-mg-1255-run-record-keeps-every-turn-s-diagnostics/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/cell-turns.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/evolution/comparative_benchmark.h   # TurnRecord, Cell::turns
src/evolution/comparative_benchmark.cpp                 # record per checked answer; write/read `turns`
tests/evolution/cell_turns_check.cpp                     # core.bench_cell_turn_diagnostics
tests/core/CMakeLists.txt                                # registration
```

**Structure Decision**: extend the existing cell record and writer; no new file format.

## Complexity Tracking

None.
