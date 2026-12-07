# Implementation Plan: Harness conversion base (test helpers, oracle allow-list, assertion map and mutation tooling)

**Branch**: `feat/mg-966-969-harness-base` (group HA) | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

MG-966 gives groups HA-HE (MG-967..MG-982) the shared tooling to convert Python harnesses to C++/CTest under
equivalence-checklist.md section 6, and converts nothing itself (FR-013).

1. **Registration helper** `mg_r7_converted_test()` in `tests/harness/harness.cmake`: declares a converted test's
   subject, allowed includes, allowed links and fixture folders in the text of the call (contract
   [registration.md](contracts/registration.md)). For a C++ program it also calls `mg_test_program` and links exactly
   `mg_test_harness` plus `ALLOW_LINKS` (the runner finalizer carries the program's link libraries into its runner, as
   for every mg_test_program; implement confirms this in mg_finalize_test_runners and adds mg_test_harness to the
   runner otherwise). `add_test` and `set_tests_properties` stay explicit beside it, so T2 property
   text stays reviewable line by line.
2. **Product-free helpers** in `tests/harness/` built as the static library `mg_test_harness` (links nothing):
   subprocess (Win32 `CreateProcessW` with pipes and job object; POSIX `posix_spawn`), planted run folders, test-only
   sha256, test-only JSON reader and canonical writer with first-difference path, and the OK-line report
   ([helpers.md](contracts/helpers.md)).
3. **`governance.r7_test_oracle_allowlist`** (`tests/governance/r7/test_oracle_allowlist.cmake`, cmake -P, LABELS
   governance): parses every `mg_r7_converted_test(` call under tests/, follows quoted includes inside the test folder
   and tests/harness/, checks includes, `mg::` symbol use and `target_link_libraries(<program> ...)` calls, and checks
   that tests/harness/ includes no product header. Planted self-test cases under `tests/harness/planted/allowlist/`.
4. **`governance.r7_tests_no_holdout_names`** (`tests/governance/r7/tests_no_holdout_names.cmake`): scans the
   registered sources, scripts, CMake files and fixture folders plus tests/harness/; its plantings are written at run
   time into the work folder from string pieces, so no committed file names the holdout.
5. **Mutation driver** `tests/harness/mutation_driver.cmake` (cmake -P) with modes `run`, `map-lint`,
   `props-snapshot`, `props-compare` ([mutation-driver.md](contracts/mutation-driver.md),
   [assertion-map.md](contracts/assertion-map.md)); **`governance.r7_harness_mutation_driver`** runs every mode on the
   planted inputs under `tests/harness/planted/mutation/`.
6. **`core.r7_harness_helpers`**: Qt-free self-test program `r7_harness_selftest` plus stand-in child program
   `r7_harness_child` on `mg_core_tests`, with a planted failing assertion that must suppress the OK line.
7. **Conversion guide**: [quickstart.md](quickstart.md) is the guide groups HA-HE follow (FR-012).

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang for the Linux presets); CMake >= 3.25 script mode
**Primary Dependencies**: none beyond the C++ standard library and the OS process API; CMake `string(JSON)` for the
driver; `ctest --show-only=json-v1` for property snapshots
**Storage**: files only (case files, logs, snapshots under the converting feature's `evidence/`)
**Testing**: 3 governance cmake -P CTests + 1 Qt-free C++ CTest, each with planted failing cases
**Target Platform**: Windows x64 (record); the helpers compile on Linux via `#ifdef _WIN32` inside tests/harness only
(test code, not a product seam; tooling-portable rules do not cover tests/)
**Project Type**: test tooling
**Performance Goals**: each new CTest under 60 s; the allow-list scan reads source text only
**Constraints**: no product header or library in tests/harness/; no edits to tracked files by the driver; nothing
under out/ is opened; no Python added; mg_core untouched
**Scale/Scope**: ~6 helper sources (~900 lines), 3 cmake -P scripts (~700 lines), planted fixtures, 4 CTests

## Constitution Check

| Principle | Result |
|---|---|
| I Native Windows toolchain, CMake presets, no MinGW | pass |
| II Offline, deterministic core; mg_core Qt-free (untouched) | pass |
| V Test-first, evidence-backed (planted cases for every check; mutation logs as evidence) | pass |
| VI Honest quality (OK line only on ok outcome; skip cannot become pass) | pass |
| VII Provenance and privacy (no holdout access; no user paths in committed files) | pass |
| Tooling is C++ and CMake (no new Python) | pass |

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/966-mg-966-harness-conversion-base/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/ (registration.md, helpers.md, mutation-driver.md, assertion-map.md, governance-checks.md)
└── checklists/
```

### Source Code (repository root)

```text
tests/harness/
├── harness.cmake               # mg_r7_converted_test(), mg_test_harness library, harness CTests
├── subprocess.h / .cpp         # run program or script, timeout, start-failure retry
├── files.h / .cpp              # planted run folders, read/write bytes, sha256 (test-only)
├── json_canon.h / .cpp         # test-only JSON reader, canonical writer, first-difference path
├── report.h                    # check() and the OK-line report
├── mutation_driver.cmake       # run | map-lint | props-snapshot | props-compare
├── selftest/harness_selftest.cpp, selftest/harness_child.cpp
└── planted/allowlist/..., planted/mutation/...
tests/governance/r7/
├── test_oracle_allowlist.cmake
├── tests_no_holdout_names.cmake
└── harness_mutation_driver_test.cmake
tests/CMakeLists.txt            # one include(harness/harness.cmake) before the per-area includes
```

**Structure Decision**: tests/harness/ is new and owned by HA; the only shared file touched is tests/CMakeLists.txt
(one include line placed before the first per-area include, so MG-967..969 registrations can use the helper).

## Dependencies and ordering

- Predecessors MG-905, MG-907, MG-930..MG-934 gate the pass record only; no task calls their code. Every MG-966 task
  can start before M1 lands (lead decision, reversible).
- Chore C31 re-tunes RUN_SERIAL, timeouts and splits: MG-966 adds tests only and changes no existing property; the
  driver's `props-snapshot` is what later groups use against current main after their last `git merge main`.
- MG-967..MG-969 depend on the helper and the driver (same branch).

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|---|---|---|
| Own JSON reader and sha256 in tests/harness | T1: tests of product JSON/hash writers must not round-trip through product code | Reusing core/json.h would make the oracle depend on the code under test |
| Runner link union | mg_test_program objects end up in a shared runner that links all product libraries | A separate runner per converted test breaks the three-runner rule; the include and `mg::` symbol scan closes the gap (research R3) |
