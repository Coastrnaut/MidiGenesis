# Implementation Plan: The package check names how a program really ended

**Branch**: `feat/g18-audit-faults-3` (MG-3785) | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

## Summary

Start each program directly instead of through `cmake -E env`, write its status as a number, and let the reader of the results explain it.

## Technical Context

CMake scripts (3.25) and C++20 in `mg_repo_check`; no platform call, no new dependency, no network. Testing: build.package_check_loader_status (new, Windows only),
backlog.cap_0270.ac05_packaged_start_smoke, governance.r6_install_without_python, governance.qt_attribution (its self-test holds the package check's cases).

## Constitution Check

Principles I to VII: pass (offline; core untouched; tooling in CMake and C++; tests first; no result is claimed before a log shows it; the report holds file names of the
package and of Windows only, nothing private; no new dependency or licence). Post-design re-check: unchanged, pass.

## Design by FR

| FR | Where | Change |
|---|---|---|
| FR-001, FR-006, FR-007 | `cmake/start_clean.cmake` (new) | sets the clean variables, starts the program, puts them back; turns CMake's words for an abnormal end into the number |
| FR-007 | `cmake/check_package.cmake` | calls it |
| FR-002, FR-004, FR-005 | `tools/repo_check/checks/check_package.cpp` | status text; number of starts against the plan |
| FR-003 | `tools/repo_check/checks/pe_imports.h` (moved out of `lab_bin.cpp`) | the list of needed DLLs, with or without the later-loaded ones; `check_package.cpp` looks for them in the program folder, among the API set names and in System32 |

## Project Structure

`specs/3785-mg-3785-package-check-loader-status/` (spec, plan, research, contracts/fail-line.md, quickstart, tasks, checklists); the files above;
`tests/repo_check/drivers/package-check-loader-status.cmake`; the test's registration in `tests/repo_check/batches/r6-281.cmake`, `tests/windows_only.cmake` and the
core-step list; one sentence in `docs/guides/build.md`. No data-model.md: nothing is stored.
