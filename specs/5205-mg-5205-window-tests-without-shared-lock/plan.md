# Implementation Plan: Window tests no longer wait for each other

**Branch**: `perf/mg-5205-window-lock` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

## Summary

Remove `RESOURCE_LOCK qt-offscreen` from the 1065 tests whose program has its own settings and data folders; keep it on 20
with the reason beside the registration. Extend the guard governance.r8_serial_locks_b so that a copied lock is refused.

## Technical Context

**Language/Version**: CMake 3.25 or later (test registrations and one script)
**Primary Dependencies**: CTest; the isolation in tests/support/mg_test_main.h (unchanged)
**Storage**: none
**Testing**: governance.r8_serial_locks_b; five proof runs in a slot; two gates
**Target Platform**: Windows x64, and the same registrations on Linux and macOS
**Project Type**: test tooling
**Performance Goals**: SC-004 of the spec
**Constraints**: no test, assertion, size, time limit or run-alone setting changes (FR-004); this branch runs no build and no ctest suite
**Scale/Scope**: 1085 tests (459 held the lock in gate 7, 627 came later, one is gone); eight files under tests/

## Constitution Check

- Platforms and the Qt-free core: no product code changes. Pass.
- Tooling in C++ and CMake: the guard is CMake; no Python is added. Pass.
- Checks are not weakened: the scheduling changes, the tests do not; a failure puts the lock back. Pass.
- Evidence: the list, the comparison and the proof runs are kept in evidence/. Open until the slot has run them.

Checked again after the design: no change.

## Project Structure

```text
tests/qt/CMakeLists.txt                                 lock removed; comments of the kept ones
tests/private_marks.cmake, tests/shell.cmake            lock removed
tests/fluidsynth/CMakeLists.txt                         lock removed
tests/gui/studio_own_profile.cmake, tests/repo_check/batches/r6-282.cmake   comments of kept ones
tests/performance.cmake                                 comment that recommended the lock
tests/governance/repo_structure/serial_locks_b.cmake    guard
tests/test-audit.tsv                                    generated; renewed by the joiner
specs/5205-.../evidence/                                tests.tsv, changed-tests.txt, later proof.md
```

**Structure Decision**: no new files outside this folder. There is no data model and no outside contract, so neither file is written.

## Order

1. Registrations and guard (done on the branch). 2. Comparison of all registrations before and after, in a slot. 3. Proof
runs, in a slot. 4. Join, two gates, SC-004 and SC-005.
