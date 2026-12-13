# Implementation Plan: Songs of earlier runs stay, and the song index says where each came from

**Branch**: `feat/b1000-album-checks` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Four existing tests get stronger checks. Each reads all files below the first run's songs folder, runs again and compares. The planted analysis of the
experiment runner keeps a second, different song under a taken name. The index is read by column name.

## Technical Context

**Language/Version**: C++20, Qt 6 in one test; one planted analysis in Python

**Primary Dependencies**: none new

**Storage**: temporary folders of the tests

**Testing**: CTest `test_real_validation_connect`, `evidence.r7_run_entry` and the runner case of `r6_runner`, all extended (written, not run)

**Target Platform**: all

**Project Type**: desktop application with a command line

**Performance Goals**: one more run of the planted analysis; the time limits stay

**Constraints**: no request leaves the computer; no writer changes; no new Python file

**Scale/Scope**: three C++ test files and one planted analysis

## Constitution Check

- I: test code only; the core stays as it is. Pass.
- II: fixed time and seeds. Pass.
- III: the checks use the real writers, not a copy of them. Pass.
- IV: no note changes. Pass.
- V: expected values are written in the tests; running them is left to the final test run. Pass.
- VI (honest results): the stand-in model is named as such in the results, as today. Pass.
- VII: development songs only. Pass.

Re-checked after design: no violation.

## Project Structure

```text
tests/qt/test_real_validation_connect.cpp
tests/r6/r7/run_harness.cpp
tests/r6/r7/run_routes_analysis.py
tests/r6/runner/runner_harness.cpp
```

**Structure Decision**: extend the existing tests. There is no new data and no new interface, so this folder has no data model and no contract.

## Complexity Tracking

No violation.
