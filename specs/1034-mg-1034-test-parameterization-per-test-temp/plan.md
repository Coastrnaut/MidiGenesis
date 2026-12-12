# Implementation Plan: Test parameterization and per-test temp isolation (MG-1034)

**Branch**: `round8/mg-1033-1035-testlayout` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

1. Helper `tests/cmake/MidiGenesisParamTests.cmake`, included from `tests/CMakeLists.txt` right after the runner helper:
   `mg_param_tests(FAMILY <f> NAME <pattern> CASES <c...> COMMAND <args...> [PASS_REGULAR_EXPRESSION <re>]
   [TIMEOUT <s>] [ENVIRONMENT <e...>])` where `@CASE@` is replaced in NAME, COMMAND, the pass pattern and ENVIRONMENT.
   Each case: `add_test`, the same properties as before, `ENVIRONMENT TEMP/TMP/TMPDIR=<build>/test-temp/<name>`
   followed by the given ENVIRONMENT, `FIXTURES_REQUIRED mg_test_temp`; one row per case appended to
   `<build>/test-families.tsv` (written fresh at include time). On include the helper registers
   `governance.r8_test_temp_reset` (FIXTURES_SETUP mg_test_temp) running `tests/governance/r8/test_families.cmake
   MODE=reset`.
2. Checks: `tests/governance/r8/test_families.cmake` (contract in contracts/checks.md) with modes `check` (family
   counts and temp isolation from the family list plus `ctest --show-only=json-v1`), `reset` and `SELF_TEST`;
   registered as `governance.r8_test_families` and `governance.r8_test_families_selftest` in
   `tests/repo_check/batches/r8-g8.cmake`.
3. Convert six families (FR-007) in `tests/core/CMakeLists.txt` and `tests/ai/multikey/multikey.cmake` (moved by
   MG-1033): album (3), recheck (3), budget (3), multikey (4), smf (2), lab (2) = 17 cases. Program declarations
   (`mg_test_program`) stay as they are.
4. Proof: before/after `--show-only=json-v1` of the 17 cases: names, commands and pass patterns equal; property diff
   only ENVIRONMENT (TEMP/TMP/TMPDIR) and FIXTURES_REQUIRED; run the 17 cases, the reset and both checks; planted
   failing case (wrong pass pattern on one album case in a scratch configure) fails alone. Evidence:
   `evidence/properties-compare.txt` (before/after properties), `evidence/run.txt` (per-case output of the 17 cases and
   the checks), `evidence/negatives.txt` (planted failing case and the self-test fault log).

## Technical Context

**Language/Version**: CMake 3.25+ (`string(JSON)`, `execute_process`, script mode)
**Primary Dependencies**: CTest JSON listing (`--show-only=json-v1`)
**Storage**: `<build>/test-families.tsv`, `<build>/test-temp/<test>/`; evidence in the feature folder
**Testing**: targeted CTest runs through the test token
**Target Platform**: Windows of record; helper portable (TEMP/TMP/TMPDIR cover all three platforms)
**Constraints**: names, commands and pass patterns unchanged; reset removes only below `<build>/test-temp/`; no
product, history or pinned file edits
**Scale/Scope**: 1 helper, 1 check script, 3 new test names, 17 converted cases
**Unknowns**: none (research R1-R4)

## Constitution Check

- I Native toolchains: CMake only. PASS
- V Test-first: checks and self-tests (planted missing/extra case, shared TEMP, crash) before conversion. PASS
- VI Honest quality: declared counts catch silent case loss; a crash is never a pass. PASS
- II/VII: no product or history change. PASS

Post-design re-check: PASS.

## Project Structure

```text
tests/cmake/MidiGenesisParamTests.cmake      (new helper; registers governance.r8_test_temp_reset)
tests/governance/r8/test_families.cmake      (new check/reset/self-test)
tests/repo_check/batches/r8-g8.cmake         (registration, shared with MG-1033)
tests/CMakeLists.txt                         (one include line)
tests/core/CMakeLists.txt                    (5 families converted)
tests/ai/multikey/multikey.cmake             (1 family converted)
```

## Complexity Tracking

None.
