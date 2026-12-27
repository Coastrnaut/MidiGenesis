# Implementation Plan: Remaining generator math through portable_math

**Branch**: `feat/mg-1246-1283-portability-export` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Route every sin/cos/log/log2/sqrt call in `src/generators/**` and `src/orchestration/specialists/**` through
`mg::pmath` (adding `pmath::log2` and `pmath::sqrt`), add the `mg_repo_check portable-math-calls` governance check with
planted self-test cases, and add the X8 contour_wave census (`regression.x8_contour_wave_census`) beside the X1 census.
Windows hashes are verified unchanged by the X1 census, the golden tests and the new census table written from the
pre-change build.

## Technical Context

**Language/Version**: C++20 (MSVC 2022 / GCC / Clang), CMake 3.25+
**Primary Dependencies**: none new (mg_core only; Qt-free)
**Storage**: committed TSV hash table `tests/fixtures/x8_census/contour_wave_v1.tsv`
**Testing**: CTest: `core.portable_math` (extended), `governance.portable_math_calls(_selftest)`,
`regression.x8_contour_wave_census`, `regression.x1_census`, golden tests
**Target Platform**: Windows x64 (record), Linux and macOS CI
**Project Type**: native desktop/CLI with Qt-free core
**Performance Goals**: no measurable change (a handful of transcendental calls per note)
**Constraints**: Windows outputs byte-identical (FR-005); mg_core Qt-free; no frozen record rewritten
**Scale/Scope**: about 25 call sites in 11 source files

**Details moved from spec.md on 2026-12-25** (requirements review, gate 6):
- X8 census table: `tests/fixtures/x8_census/contour_wave_v1.tsv`.
- Direct-call forms: `sin`, `cos`, `tan`, `log`, `log2`, `log10`, `sqrt` called as `std::name(`, `::name(` or bare `name(`
  (not preceded by a letter, digit, `_`, `.` or `pmath::`), outside comments and strings, in `src/generators/**` and
  `src/orchestration/specialists/**` (.cpp and .h). Built as tools/repo_check/checks/portable_math_calls.cpp, with no
  exception list; MG-3786 later widened its names and folders.
- `pmath::log2`: exact for powers of two (exponent from `frexp`); otherwise `pmath::log(x)` times the binary64 constant
  1/ln 2, in a fixed evaluation order. `std::sqrt` is correctly rounded by IEEE 754. The documented error of the portable
  functions is about 1 ulp. include/midigenesis/core/portable_math.h offers no `tan` or `log10`.

## Constitution Check

- I Native toolchains: Windows record; CI on three platforms. PASS.
- II Deterministic core: this feature strengthens it (bit-reproducible math). PASS.
- IV Verified MIDI correctness: census and golden hashes guard outputs. PASS.
- V Test-first: census table written from the pre-change build, check self-test planted before conversion. PASS.
- VI No unsupported claims: exp/pow explicitly out of scope. PASS.

## Project Structure

```text
include/midigenesis/core/portable_math.h     # + log2, sqrt
src/core/portable_math.cpp                   # + log2, sqrt
src/generators/{melody,catalog,melodic_expectation,rhythm_arrangement,arrangement_templates}.cpp
src/generators/engines/{math_engines,spectral_mappings,integer_sequences}.cpp
src/generators/textures/groove_algorithms.cpp
src/orchestration/specialists/{expression_specialist,specialist_stage}.cpp
tools/repo_check/checks/portable_math_calls.cpp          # new check
tests/repo_check/batches/mg-1246.cmake                 # check registration (batch file, globbed)
tests/cmake/x8_contour_wave_census.cmake                 # census driver
tests/fixtures/x8_census/contour_wave_v1.tsv             # census table
tests/regression/CMakeLists.txt                          # census registration
tests/core_standalone/portable_math_check.cpp            # log2/sqrt cases
tests/test-audit.tsv, tests/governance/dispositions.json # audit rows for new tests (if required)
```

**Structure Decision**: existing layout; one new check file and one new census driver.

## Phase sequencing

1. Write the X8 table from the unchanged build (baseline), then convert; the census must still pass.
2. Add pmath::log2/sqrt with reference cases.
3. Convert call sites file by file; run X1/X8/golden tests.
4. Add the check and its self-test; register; audit rows.

## Complexity Tracking

None.
