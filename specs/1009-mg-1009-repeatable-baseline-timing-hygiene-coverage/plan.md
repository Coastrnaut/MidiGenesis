# Implementation Plan: Repeatable baseline, timing hygiene and coverage denominator

**Branch**: `round8/mg-1005-1010-census` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1009-mg-1009-repeatable-baseline-timing-hygiene-coverage/spec.md`

## Summary

Three tools for the Round 8 F06-a baseline (R8F06-AC01..AC03):

1. A CMake driver `tests/governance/r8/baseline_repeatable.cmake` (modes `record` and `compare`) that generates the five
   development cases twice with the built `midigenesis` (seed 2026, offline), hashes each file and its event dump from
   the independent SMF oracle (`mg_oracle_smf --dump`), and writes the baseline record `mg.repeatable_baseline/1`
   naming the build identity; `compare` refuses different builds and reports per-case mismatches.
2. `mg_repo_check timing-summary` over MG-1008 manifests (`mg.timing_sample/1`): grouping, medians, ranges, raw
   values, exclusions with reasons and refused comparisons.
3. `mg_repo_check coverage-denominator` over an MG-1007 catalog and a CTest JUnit file (plus an optional mutation
   map): per-capability and critical counts, uncatalogued-test and unknown-killer defects; branch coverage and
   planted-fault runs stated as deferred to F24.

Both commands live in one new source file, `tools/repo_check/checks/timing_summary.cpp`; the checker's CMakeLists globs
`checks/*.cpp`, so the shared file S1 (`tools/repo_check/CMakeLists.txt`) needs no edit.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang); CMake 3.25+ scripts.
**Primary Dependencies**: mg_repo_check helpers (`readJson`/`mg::Json`, `xml_lite.h`, `Reporter`, `TempTree`,
`runCaptured`), `oracle::sha256Hex` already linked into mg_repo_check; `midigenesis` and `mg_oracle_smf` binaries for
the CMake driver.
**Storage**: Files only: input manifests, catalog TSV, JUnit XML, mutation map TSV; outputs TSV in `--out DIR`.
**Testing**: CTest: `governance.r8_timing_summary_selftest`, `governance.r8_coverage_denominator_selftest` (planted
cases in C++), `governance.r8_baseline_timing_fixture` and `governance.r8_baseline_coverage_fixture` (planted files in
`tests/governance/r8/baseline_fixture/`), `governance.r8_baseline_repeatable` (real CLI, five cases, plus planted
compare negatives).
**Target Platform**: Windows x64 primary; the code is portable (Linux, macOS development).
**Project Type**: repository tooling (CLI subcommands and CTest drivers).
**Performance Goals**: each test well under a minute (five generations of a few seconds each).
**Constraints**: offline; no provider, no real_validation, no holdout; no product timing samples during the paid
window; Qt-free (mg_repo_check links mg_core only); no Python.
**Scale/Scope**: manifests of tens of samples; catalogs of about 2000 rows.

## Constitution Check

| Principle | Status |
|-----------|--------|
| Qt-free core; mg_core never links Qt | Pass: mg_repo_check is Qt-free; nothing in src/core changes. |
| Offline default, zero outbound connections | Pass: generation is offline, no provider; no network code. |
| C++/CMake tooling, no new Python | Pass: C++ subcommands and a CMake driver. |
| Preserve fixture hashes / historical evidence | Pass: no golden or fixture changes; outputs go to the build tree. |
| Tests for every requirement, negative cases | Pass: self-tests and fixtures cover each FR; planted negatives for every refusal. |
| No fabricated measurement | Pass: no timing sample taken; planted manifests are labelled planted. |

Post-design re-check: unchanged (Pass).

## Project Structure

### Documentation (this feature)

```text
specs/1009-mg-1009-repeatable-baseline-timing-hygiene-coverage/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/baseline-cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/repo_check/checks/timing_summary.cpp        # new: timing-summary and coverage-denominator
tests/governance/r8/baseline_repeatable.cmake      # new: record/compare driver
tests/governance/r8/baseline_fixture/              # new: planted manifests, catalog, JUnit, mutation map
tests/governance/r8/baseline_fixture.cmake         # new: runs both commands on the planted files
tests/repo_check/batches/r8-g2.cmake               # append registrations
tests/repo_check/parity/r8-g2.json                 # append parity entries for the self-tests
```

**Structure Decision**: one C++ source for both commands (they share the TSV writer and the small statistics), one
driver for the CLI baseline, one driver for the planted fixtures.

## Complexity Tracking

None.
