# Implementation Plan: Runner family D Python tests converted (MG-1083b)

**Branch**: `round8/mg-1083bcd-famd` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Three governance tests of the runner (tests/r6/runner/test_deviation.py `planted` and `report`,
test_unvalidated_method.py) become three new cases of the existing MG-972 C++ program `r6_runner_harness`
(mg_core_tests), which already plants runner roots exactly as plant.py does and runs the retained runner and stats.py
as subprocesses. The CTest names, labels, timeouts and pass lines stay. The planted mode's subject moves from the
pre-MG-963 Python report function to `mg_evidence deviations` (its native successor, which the repository's runner
forwards to). The census and family D map are updated: the oracle's own parity test and pin writer move to the
stats-oracle exception, the runner fixture analyses to MG-1085, oracle_runner.py to MG-1083c, slice B is closed.

## Technical Context

**Language/Version**: C++20 (test program), CMake 3.25+
**Primary Dependencies**: tests/harness (mg_test_harness: subprocess, files, test-only JSON, report); no product library
**Subjects (subprocesses)**: scripts/experiments/run_experiment.py and freeze.py (retained, lead rule T4), stats.py
(oracle, owner Q1) through the planted analyses, `mg_evidence deviations|deviation-summary`, `midigenesis_studio_core
stats describe`, git (planted histories)
**Testing**: the three CTests; targeted runs through the test token; mutation runs on a copy of the case source
**Target Platform**: Windows x64 (record), Linux/macOS dev; no platform-specific code added
**Constraints**: offline; temporary folders only; never the repository tree except the MG-721 evidence path given by
`--evidence`; no holdout path
**Scale/Scope**: 3 tests, ~45 old assertions, 12 planted fixtures

## Constitution Check

- I Native toolchains: C++/CMake only, no new Python (the Python removed) - PASS.
- II Offline/deterministic: planted inputs, fixed git dates - PASS.
- V Test-first, evidence-backed: assertion maps, side-by-side and mutation logs before deletion - PASS.
- VI Honest quality: expected values hand-written or fixture `expect`; no assertion silently dropped - PASS.
- VII Provenance: no frozen record, registration, deviation or pinned file touched - PASS.

## Project Structure

```text
tests/r6/runner/runner_harness.cpp            # + cases deviation_planted, deviation_report, unvalidated_method
tests/governance/CMakeLists.txt               # the three add_test commands now run mg_core_tests r6_runner_harness
tests/r6/runner/test_deviation.py             # deleted after the proof
tests/r6/runner/test_unvalidated_method.py    # deleted after the proof
tests/governance/r8/python_census.tsv         # rows reclassified / removed
tests/governance/r8/family_d.tsv              # rows removed / moved
tests/governance/r8/family_d_slices.tsv       # MG-1083b row removed, completion comment
tests/governance/r8/mg965_reconciliation.tsv  # consumer lists equal the tree
specs/1083b-.../evidence/                     # assertion maps, side-by-side logs, mutation log
```

**Structure Decision**: extend runner_harness.cpp (its Planted class is the plant.py port) instead of a new program;
the NAME pattern of its mg_r7_converted_test call gains `deviation_*`, the FIXTURES list gains planted_deviations.

## Complexity Tracking

None.
