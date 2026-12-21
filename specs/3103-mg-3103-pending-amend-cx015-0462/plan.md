# Implementation Plan: Every turn of a model-arm cell keeps its full diagnostic list (MG-3103)

**Branch**: `feat/g-prompt-checks` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

In the comparative benchmark (src/evolution/comparative_benchmark.cpp) the model-arm loop checks each answer with
`checkPlan(..., kMaxTurnDiagnostics)` (100) and stores the cut list. The turn record now takes the uncut list (the
repair message keeps its first 20), the constant `kMaxTurnDiagnostics` goes, and a new public check
`turnRecordDefects(const Cell&)` lists the rule breaks of FR-002; `reportFromJson` refuses a report whose cell has one
(`bench.turns_incomplete`). A new test covers both stories with a scripted mock.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core only (Qt-free) | **Storage**: run report JSON (unchanged
shape) | **Testing**: CTest `core.bench_turns_full_diagnostics` (new program `bench_turns_full_check` on the
mg_core_tests driver) | **Target Platform**: Windows x64 record; Linux, macOS | **Project Type**: core library |
**Performance Goals**: n/a | **Constraints**: offline, scripted mock, 0 USD; offline cells byte-identical |
**Scale/Scope**: ~40 lines of code, ~120 lines of test

## Constitution Check

- II offline deterministic core: mock provider only, no send. PASS.
- IV/V honest verification: planted cut lists must be refused; MG-1255's own test reruns unchanged. PASS.
- VII provenance: the record keeps errors only, never prompt or plan text (as MG-1255). PASS.
Post-design: unchanged, PASS.

## Project Structure

```text
include/midigenesis/evolution/comparative_benchmark.h   # TurnRecord comment; turnRecordDefects(); kMaxTurnDiagnostics removed
src/evolution/comparative_benchmark.cpp                 # uncut turn list; reportFromJson refuses bench.turns_incomplete
tests/evolution/turns_full_check.cpp                    # new test program
tests/evolution/CMakeLists.txt                          # registers core.bench_turns_full_diagnostics
tests/r6/end_user_paths/honesty-reasons.json            # unchanged: the test-runners entry covers mg_core_tests.exe
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # only if the core filter drops the test
```

**Structure Decision**: a new test file beside MG-1255's cell_turns_check.cpp, which stays unchanged (SC-004).

## Complexity Tracking

None.
