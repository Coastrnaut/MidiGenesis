# Implementation Plan: Convert the runner and process harnesses (MG-972)

**Branch**: `feat/mg-931-975-entries-runner` | **Date**: 2026-12-08 | **Spec**: [spec.md](spec.md)

## Summary

The eight MG-666 runner tests become one C++ test program `r6_runner_harness` (tests/r6/runner/runner_harness.cpp, run
by `mg_core_tests`, one case per CTest) that builds the planted root of plant.py itself and runs the retained runner and
freeze.py as `python -I` subprocesses. `governance.r6_test_lists_per_area` becomes the cmake -P script
tests/r6/process/test_lists_per_area.cmake. test_deviation.py and test_unvalidated_method.py stay Python (in-process
imports, rule T4). Each old file is deleted in the commit that adds its proof (assertion map, mutation log, property
comparison) under `evidence/`.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), CMake 3.25 script mode; the subject stays Python 3 (run_experiment.py,
freeze.py, fixture analyses e90-e97)
**Primary Dependencies**: tests/harness (`mg_test_harness`: subprocess, test-only sha256, JSON reader, Report)
**Storage**: planted roots in fresh folders under the system temporary folder, removed afterwards
**Testing**: CTest names and properties unchanged; MG-966 mutation driver for the mutation run and property comparison
**Target Platform**: Windows x64 (runs of record), Linux and macOS development builds
**Project Type**: test harness conversion
**Performance Goals**: each case within its unchanged 600 s timeout
**Constraints**: T1 (no expected value through the code under test; allow-lists declared), T2 (names, labels,
RUN_SERIAL, timeout, working directory, skip reason, pass condition unchanged); inputs P only; no holdout access
**Scale/Scope**: 8 + 1 converted tests (about 830 lines of Python), 3 retained

## Constitution Check

- Principle I (platforms): no platform code beyond the Windows error-mode probe, which is guarded by `_WIN32` like the
  old `sys.platform` check. PASS.
- Qt-free core: the program links only `mg_test_harness`, no product library. PASS.
- C++/CMake tooling first (owner 2026-12-04, Round 7 rule T4): Python only where the subject is retained Python run as a
  subprocess or imported in-process by a retained test. PASS.
- Offline, no spend, no holdout: planted roots and dry/registered runs on planted roots only. PASS.

## Project Structure

```text
tests/r6/runner/runner_harness.cpp        # new: the eight cases
tests/r6/process/test_lists_per_area.cmake  # new: the layout and name-snapshot check
tests/governance/CMakeLists.txt           # registrations (mg_r7_converted_test + unchanged add_test properties)
tests/r6/runner/test_{runner,method_gate,raw_p_only,wrong_build,bin_root,claim_table_rules,refuses_changed_hash,null_report}.py  # deleted
tests/r6/process/test_test_lists_per_area.py  # deleted
specs/972-.../evidence/                   # assertion maps, mutation cases and logs, property snapshots, mutation-run.cmake
```

## Post-design Constitution Check

Unchanged: PASS.
