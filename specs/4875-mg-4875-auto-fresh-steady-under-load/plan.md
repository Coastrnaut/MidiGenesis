# Implementation Plan: auto fresh end-to-end test steady under load (MG-4875)

**Branch**: `fix/mg-4875-kill-points` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

Test-only. The KILL step of tests/cli/group4/auto_fresh_end_to_end.cmake gets bounded extra starts (FR-001) and one kill
folder per start (FR-002); the final checks stay (FR-003). No product file changes.

## Technical Context

**Language/Version**: CMake script (3.25), run by CTest
**Primary Dependencies**: tests/cli/kill_at_write.cmake; the `studio` binary
**Testing**: `cli.group4.auto_fresh_end_to_end` (TIMEOUT 900)
**Target Platform**: Windows (record), Linux, macOS
**Constraints**: total time stays under 900 s: at most 52 starts of a 4-evaluation offline mock run
**Scale/Scope**: one test file

## Constitution Check

- C++/CMake tooling only: a CMake test script. PASS
- Offline mock, 0 USD. PASS
- The requirement is not weakened (FR-003). PASS

## Design

- Points list: 1..12, then 10 x (3 4 5 6). Before each start after the twelfth, count stored runs from the restart run + 1
  to the restart run + starts so far (`studio auto log --run N` exit 0) and stop when greater than the finished starts.
- `_n_points` counts starts made, so the final loop reads exactly the run numbers used.
- Kill folder `kill-<start number>`.

## Checks (after gate 6, through the test token)

- `ctest -R "^cli\.group4\.auto_fresh_end_to_end$" --repeat until-fail:20 -j 8` while the machine is under agent load.
- Gate 7 runs it in the product guard tier.
