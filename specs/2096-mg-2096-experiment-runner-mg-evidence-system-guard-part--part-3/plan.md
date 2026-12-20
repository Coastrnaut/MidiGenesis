# Implementation Plan: Package check refuses test-only libraries (MG-2096)

**Branch**: `feat/g005-runner` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

Add a static rule to `mg_repo_check check-package`: any shipped file whose lower-case name matches one of the test-only
library patterns (Qt test, Qt Quick test, GoogleTest, GoogleMock, Catch2, Boost.Test) is reported as
`test-only library shipped: <path>` and the check exits 1. Three planted failing packages and two passing ones join the
check's planted cases; the acceptance CTest runs the check's self-test.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang on Linux and macOS)

**Primary Dependencies**: mg_repo_check (check_package.cpp, release helpers)

**Storage**: none (reads the package folder)

**Testing**: CTest `backlog.cap_0490b.ac01_refuse_test_dll_in_package` (`mg_repo_check check-package --self-test`,
PASS_REGULAR_EXPRESSION on the self-test OK line), registered in tests/repo_check/batches/g005.cmake; the existing
`governance.qt_attribution` self-test (which also runs the check-package cases) still passes

**Target Platform**: Windows x64 of record; Linux and macOS dev builds

**Project Type**: repository/release check

**Performance Goals**: no measurable change (a name comparison per file)

**Constraints**: portable standard C++, no process start, existing problem lines and the package report unchanged

**Scale/Scope**: one source file edit, one test batch file

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++/CMake only | Pass |
| II Local-first, offline, deterministic core | read-only, deterministic | Pass |
| III Modular engines | one rule inside the existing check | Pass |
| IV Verified MIDI correctness | not touched | Pass |
| V Proportionate verification | planted packages, failing and passing | Pass |
| VI Honest quality claims | not applicable | Pass |
| VII Provenance and privacy | not applicable | Pass |

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/2096-mg-2096-experiment-runner-mg-evidence-system-guard-part--part-3/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/check.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/repo_check/checks/check_package.cpp   # the rule and planted cases
tests/repo_check/batches/g005.cmake         # acceptance registration
```

## Complexity Tracking

None.
