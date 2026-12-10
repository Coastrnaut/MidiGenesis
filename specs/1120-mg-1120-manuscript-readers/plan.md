# Implementation Plan: MG-1120 Manuscript readers (F43-D6)

**Branch**: `round8/specs-wave5` (design); implementation on a Round 8 branch after the experiments end | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

1. Baseline on the base commit: record the drift verdict counts (`governance.r6_drift_*`) and the rendered tables bytes
   (`governance.r6_tables_*`) to `tests/r6/paper/drift/fixtures/base-results.json` with the base SHA.
2. Fixture: `tests/r6/paper/drift/fixtures/manuscript-no-appendix.md` = base manuscript cut before `## Appendix A.`.
3. Drift test: `tests/r6/paper/drift/drift.cpp` gains an optional manuscript input (the fixture or the real file;
   default the real file, `c.manuscript`), runs both, and compares verdict counts with the baseline. DRF-026 and
   DRF-007 (real manuscript unchanged) stay.
4. Tables: `tools/evidence/tables.h` `kManuscriptFile` unchanged; the tables tests run on both inputs and compare bytes.
5. New check `mg_repo_check manuscript-markers` (`tools/repo_check/checks/manuscript_markers.cpp`), CTest
   `governance.r8_manuscript_markers` (clean on the repo, planted fixture with an appendix marker fails).

## Technical Context

**Language/Version**: C++20, CMake 3.25 | **Primary Dependencies**: `mg_evidence tables`, `mg_repo_check` |
**Testing**: `governance.r6_drift_{clean,planted,unmarked}`, `governance.r6_tables_{render,deterministic,all_outcomes}`,
new `governance.r8_manuscript_markers` | **Target Platform**: Windows x64 record; Linux, macOS CI |
**Constraints**: offline; manuscript read-only (DRF-007); no research text edits | **Scale/Scope**: about 2 h

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains (C++ check) | PASS |
| II Offline | PASS |
| V Evidence (baseline, planted case) | PASS |
| VI Honest claims (drift guard kept) | PASS |

Post-design: PASS.

## Project Structure

```text
tests/r6/paper/drift/drift.cpp, fixtures/manuscript-no-appendix.md, fixtures/base-results.json
tools/repo_check/checks/manuscript_markers.cpp (+ registration), its CTest and planted fixture
```

## Complexity Tracking

None.
