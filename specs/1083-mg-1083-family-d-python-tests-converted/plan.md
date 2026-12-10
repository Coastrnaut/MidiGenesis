# Implementation Plan: Family D Python tests converted (slice A)

**Branch**: `round8/mg-1081-1085-realrun` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Two committed tab-separated files describe family D: `tests/governance/r8/family_d.tsv` (one row per family D file:
path, kind, tests, slice, reason) and `tests/governance/r8/family_d_slices.tsv` (slice id, area, files, tests,
assertions kept, expected-value source, hours). The MG-1082 `python-census` check reads both and adds the defect kinds
map-unknown, map-stale, map-kind, map-duplicate, map-slice and map-route, with planted self-test cases. The starting
tests are taken once from the Release build's `ctest --show-only=json-v1` (tests whose command names the file); helper
importers come from the MG-1082 consumer rule. Nothing else changes.

## Technical Context

**Language/Version**: C++20 (mg_repo_check), CMake; one-off generation by hand with `python -I` in the agent scratch
folder (not committed)
**Testing**: existing `governance.r8_python_census` and `_selftest` (new cases); targeted `governance.r7_thin_wrappers`
**Constraints**: offline, read-only, no Python in the check, no build listing in the check
**Scale/Scope**: 138 map rows, about 10 slices

## Constitution Check

C++/CMake tooling, Qt-free, offline, no evidence or gated file touched, no Python added to the repository: PASS.

## Project Structure

```text
tools/repo_check/checks/python_census.cpp      # + family D map and slice rules
tests/governance/r8/family_d.tsv               # map (FR-001)
tests/governance/r8/family_d_slices.tsv        # slice plan (FR-003)
specs/1083-mg-1083-family-d-python-tests-converted/  # plan docs
```

**Structure Decision**: extend the MG-1082 check (one census run covers both files; no new CTest names).
