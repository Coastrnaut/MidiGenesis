# Implementation Plan: Remove the unused comparison mode in the CI evidence test

**Branch**: `feat/b1000-cleanup-b` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

`tests/ledger_cpp/ci_evidence.cmake` loses its `PARITY`, `PYTHON` and `PARITY_REPORT` options, the second run of every
case and the report table. The seven cases and their checks stay as they are.

## Technical Context

**Language**: CMake script (3.28). **Testing**: CTest `governance.ci_evidence`, registered in
`tests/ledger_cpp/CMakeLists.txt:120`, which passes none of the three options. **Constraints**: the registration file keeps its
lines, because the test audit records them.

## Constitution Check

| Principle | Result |
|---|---|
| I Toolchains | PASS: CMake and C++ only; no platform difference |
| II Offline core | PASS: no product code, no network |
| V Test first, evidence | PASS: the test itself is the subject; its cases and expectations stay |
| VI Honest claims | PASS: nothing is called passed; the tests run in the one full run |
| VII Provenance | PASS: no outside material |

Checked again after the design: no change.

## Project Structure

### Documentation (this feature)

spec.md, plan.md, research.md, data-model.md, quickstart.md, checklists/, tasks.md, analyze.md. No contracts folder: the
script has no outside user.

### Source Code (repository root)

```text
tests/ledger_cpp/ci_evidence.cmake   the only changed file
```
