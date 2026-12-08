# Implementation Plan: Runner failure stand-ins, recorded-input no-peek checks and the fixture regeneration test (MG-975)

**Branch**: `feat/mg-931-975-entries-runner` | **Date**: 2026-12-08 | **Spec**: [spec.md](spec.md)

## Summary

Four new tests, registered together in tests/r6/runner/r7_runner_checks.cmake (included from
tests/governance/CMakeLists.txt): `evidence.r7_runner_failure_standins` (a `failure_standins` case of the MG-972 program
`r6_runner_harness`, driving the retained runner against the test-only stand-in `mg_studio_failure_standin`),
`governance.r7_recorded_inputs_no_peek` (test program `r7_recorded_inputs_no_peek` on `mg_core_tests`),
`governance.r7_fixture_regeneration` and `governance.r7_residual_python` (cmake -P scripts). The kit files live in
tests/r6/r7: the residual template, the planted-fixture mapping, the no-peek allow-list and the regeneration registry.
No old Python harness exists for these tests, so nothing is deleted.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), CMake 3.25 script mode; the runner stays Python 3 (subprocess only)
**Primary Dependencies**: tests/harness (`mg_test_harness`: subprocess, test-only sha256, JSON reader, Report); git for
`ls-files`; the built `mg_evidence` (refusal cases) and `midigenesis_studio_core` (regeneration)
**Storage**: planted roots under the system temporary folder or the test's binary folder, removed afterwards
**Testing**: CTest; each test runs planted self-tests before the repository check
**Target Platform**: Windows x64 (runs of record), Linux and macOS development builds (start-failure mode Windows only)
**Project Type**: test tooling
**Performance Goals**: stand-ins within 600 s (three runs with a 5 s call timeout); no-peek and regeneration within 600 s
**Constraints**: T1, inputs D/S/P only, never out/r6-holdout or its backup (the CTest scan never walks out/), no network
**Scale/Scope**: about 1,100 lines of C++ and CMake, 4 data files

## Constitution Check

- Principle I (platforms): the stand-in's exit codes are chosen per platform (`_WIN32`), no other platform code. PASS.
- Qt-free core: test programs link only `mg_test_harness`; the stand-in links nothing. PASS.
- C++/CMake tooling (Round 7 T4): no new Python except the residual template a conversion copies. PASS.
- Offline, no spend, no holdout: planted inputs, dry runs, development inputs; certificate mode refuses holdout paths. PASS.

## Project Structure

```text
tests/r6/runner/r7_runner_checks.cmake        # registrations of the four tests and the stand-in target
tests/r6/runner/studio_failure_standin.cpp    # crash / hang / startfail by MG_STUDIO_STANDIN
tests/r6/runner/runner_harness.cpp            # + case failure_standins (FS-001..005)
tests/r6/runner/recorded_inputs_no_peek.cpp   # NP-001..015 self-tests, NP-100.. repository, refusal cases
tests/r6/runner/fixture_regeneration.cmake    # FR-001..004
tests/r6/runner/residual_python.cmake         # RS-001..004
tests/r6/r7/{no-peek-intermediates,regeneration,planted-fixture-kit}.json, residual_template.py
tests/r6/end_user_paths/honesty-reasons.json  # the two cmake scripts under cmake-scripts
```

## Post-design Constitution Check

Unchanged: PASS.
