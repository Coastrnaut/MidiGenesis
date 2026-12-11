# Implementation Plan: Dependency-aware test selection with full fallback (MG-1036)

**Branch**: `round8/mg-1036-1052-select-release` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1036-mg-1036-dependency-aware-test-selection/spec.md`

## Summary

Add a reviewed path map (`cmake/test_selection_map.tsv`), a Qt-free `mg_repo_check test-select` subcommand that turns
changed paths into a selection (map rows plus the tests' declared inputs from the CTest JSON listing; full-gate on any
unknown, mapped-full, stale-row or too-many case) and verifies per-case JUnit results, and a CMake driver
(`cmake/test_select.cmake`) that recomputes the changed paths and the listing on every run, deletes the previous
record, runs ctest on the selection or on the full `tier_gate`, and calls the verifier. Two checks: the subcommand's
self-test and a planted end-to-end check on a planted git repository and a planted LANGUAGES NONE ctest project.
No test registration, label, preset, compile or workflow change outside the new files.

## Technical Context

**Language/Version**: C++20 (mg_repo_check, Qt-free, mg_core JSON reader); CMake 3.25+ script mode (CMake 4.4 host)
**Primary Dependencies**: CTest `--show-only=json-v1` (helpers/ctest_json.cpp, MG-1005), CTest `--output-junit`,
git (`diff --name-status -M`, `status --porcelain`), MG-1014 label `tier_gate` / `tier_fast`
**Storage**: selection record and results under the caller's OUT folder; nothing cached between runs
**Testing**: `governance.r8_test_select_selftest` (planted cases in C++), `governance.r8_test_select_fixture`
(planted repository + planted ctest project, driver tests/governance/r8/test_select.cmake); regression
`^(governance|docs|build)\.`
**Target Platform**: Windows x64 of record; portable C++ and CMake (Linux/macOS)
**Project Type**: build and test infrastructure tool
**Performance Goals**: none measured (no timing runs); the subcommand reads one listing (a few MB) once
**Constraints**: no process start in mg_repo_check; no docs read as a build/test step; no change to test
registrations, tier labels or the batch gate; token wrappers for builds and tests; never reads out/, the frozen
bin-root or the holdout
**Scale/Scope**: about 2,000 registered tests; the real map starts with about 15 rows

## Constitution Check

- I Native toolchains, Windows of record: C++ and CMake only, no new Python; no compile flag change. PASS
- II Local-first, offline: no network; git and ctest are local. PASS
- III Modular engines: tooling only, mg_core untouched (read-only JSON use). PASS
- IV MIDI correctness: not affected. PASS
- V Test-first: the self-test and fixture check are registered first and fail before the subcommand exists. PASS
- VI Honest quality: unknown means full gate or refusal, skipped/missing cases are `not-run` with an `incomplete`
  aggregate, fixture check prints SKIPPED (never pass) without git. PASS
- VII Provenance and privacy: the record holds repository paths and test names only. PASS

Post-design re-check (after Phase 1): unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1036-mg-1036-dependency-aware-test-selection/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/test-select.md
└── tasks.md
```

### Source Code (repository root)

```text
cmake/test_selection_map.tsv                  # new: reviewed path map (pattern, selector, note)
cmake/test_select.cmake                       # new: driver (changed paths, listing, select, run, verify)
tools/repo_check/checks/test_select.cpp       # new: test-select subcommand (+ --verify, --self-test)
tests/repo_check/batches/r8-g11.cmake         # new: group batch file (registration list untouched)
tests/governance/r8/test_select.cmake         # new: planted end-to-end check (AC01-AC04)
```

**Structure Decision**: the subcommand registers itself (MG_REPO_CHECK) and the batch file is globbed, so no shared
registration list is edited (S1 rule). CMakePresets.json (S4) is not touched: the driver takes BUILD_DIR and CONFIG.

## Complexity Tracking

No constitution violations.
