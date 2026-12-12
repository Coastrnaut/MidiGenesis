# Implementation Plan: Family D slice e: stats oracle tests disposed and their parity coverage recorded

**Branch**: `round8/mg-1083efh-famd` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1083e-mg-1083e-stats-oracle-tests/spec.md`

## Summary

The eight tests/r6/stats Python tests are tests of the stats parity oracle (scripts/experiments/stats.py, imported
in-process) and of retained pipeline modules; rule T4 and CLAUDE.md keep them in Python until governance.r6_stats_parity
covers every method. This slice records a per-assertion disposition (evidence/disposition.md), converts nothing that
tests retained Python, and adds a native coverage record (tests/governance/r8/stats_oracle_coverage.tsv) with a repo
check `stats-oracle-coverage` that ties each stats.py function the tests call to a native parity method or `-`, so the
point at which the oracle tests may go is measurable and cannot drift.

## Technical Context

**Language/Version**: C++20 (mg_repo_check, tools/repo_check), CMake 3.28 presets; data in TSV
**Primary Dependencies**: tools/repo_check framework (repo_check.h: Context, Report, TempTree, readText, splitLines);
the parity cases tests/oracles/stats_methods/parity/cases.json (read as text: `"method": "<name>"` tokens)
**Storage**: committed files only
**Testing**: CTest governance.r8_stats_oracle_coverage (real tree) and governance.r8_stats_oracle_coverage_selftest
(planted trees), plus governance.r8_python_census and its self-test (unchanged rules)
**Target Platform**: Windows x64 of record; Linux/macOS build the same check (no platform code)
**Project Type**: repository governance check
**Performance Goals**: under 1 s on the real tree
**Constraints**: offline, no process start, no Python, no Qt in the check; never edits registration/deviation/frozen files
**Scale/Scope**: 8 test files (216 assertion sites), ~95 stats.py functions called, 15 parity methods

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I Native toolchains: C++/CMake check, no MinGW, no new Python (PASS).
- II Offline, deterministic core: the check reads committed files only; mg_core untouched (PASS).
- III Modular: one self-registering check file and one batch file; no shared list edited (PASS).
- IV MIDI correctness: not touched (PASS).
- V Test-first, evidence: self-test with four planted defects; disposition evidence names file and line (PASS).
- VI Honest quality: the record states "every method covered: no" instead of implying coverage (PASS).
- VII Provenance and licence: no copied material (PASS).
- Scope constraint (stats parity oracle stays until parity covers every method; rule T4): honoured, no oracle test
  converted or deleted (PASS).

## Project Structure

### Documentation (this feature)

```text
specs/1083e-mg-1083e-stats-oracle-tests/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/stats-oracle-coverage.md
├── evidence/disposition.md      # per-assertion disposition (FR-001..002)
└── tasks.md
```

### Source Code (repository root)

```text
tools/repo_check/checks/stats_oracle_coverage.cpp   # new check (globbed by tools/repo_check/CMakeLists.txt)
tests/repo_check/batches/r8-mg1083e.cmake           # registration (globbed)
tests/governance/r8/stats_oracle_coverage.tsv       # coverage record
tests/governance/r8/family_d_slices.tsv             # MG-1083e row: assertions column records the outcome
```

**Structure Decision**: follow the MG-1082 python-census pattern (one check file, one batch file, one data file).

## Complexity Tracking

None.
