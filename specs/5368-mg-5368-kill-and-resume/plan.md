# Implementation Plan: A run of all entries can be stopped at every point and resumed

**Branch**: `feat/mg-5368-kill-and-resume` | **Date**: 2026-12-30 | **Spec**: [spec.md](spec.md)

## Summary

One new test program with three modes. It makes a small run of two entries, reads the names of all points from an uninterrupted
run, ends a run by force at each of them, resumes it and compares. The entries are a stand-in: the same test program, started
in the entry's place. No product code changes.

## Technical Context

**Language/Version**: C++20, a program of `mg_core_tests`, Qt-free
**Primary Dependencies**: the test helpers that exist: tests/r6/hb (made-up root, kill of a process tree), journal_common.h
**Storage**: a temporary folder of its own
**Testing**: CTest `evidence.run_all_stopped_between_records`, `evidence.run_all_stopped_in_record`, `evidence.run_all_stopped_in_file`
**Target Platform**: Windows, Linux, macOS
**Performance Goals**: under 10 s for each test (FR-010); about 20 short program runs in each
**Constraints**: only options that `run-all` has already (`--test-pause-file`, `--test-pause-at`, `--test-runner`, `--test-probe-cmd`)
**Scale/Scope**: one source file of about 330 lines, three CTest entries, one list

## Constitution Check

| Rule | Holds |
|---|---|
| Qt-free core | yes, mg_core isn't touched; the test starts `midigenesis`, `mg_evidence` and itself, none of them a window program |
| Offline default | yes, nothing is sent; the self-check watches a `--version` call |
| Evidence kept, records of finished features not reopened | yes: tests only. MG-789, MG-971 and MG-1200 stay as they are |
| Frozen experiment files | not touched |
| No new Python | yes, and the test needs none |

## Project Structure

```text
tests/evidence/run_all_stops/run_all_stops.cpp   the program: between | record | file, and `entry`, the stand-in
tests/r6/experiments.cmake                       the three CTest entries; the comment that named the retired tests
tests/gate_scope.cmake                           the three names in MG_GATE_JOINED_TESTS
```

CMake makes these tests only when it finds Python, because the helpers they use are declared in that block. The tests don't start it.

## Complexity Tracking

None.
