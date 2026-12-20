# Implementation Plan: Locality and fault recovery counts (MG-1938)

**Branch**: `feat/g008-workspace` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1938-mg-1938-song-workspace-researcher-measure/spec.md`

## Summary

- Locality (Qt-free, mg_core orchestration): `measureLocality(base, result, scopes)` over the existing ingestion scope
  type (role, whole song, 1-based bar range, tracks). Notes are matched by stable id; a note is outside when its base
  and result positions (track, 1-based start bar) are covered by no scope; changed = added, removed or any field
  different. Returns changed, outside (denominator) and up to 20 named examples, plus a one-line report carrying the
  secondary-measure label. Checked by a core test over a person's edit, two parallel role batches and a planted change.
- Fault recovery tally: the fault harness (tests/fault/fault_harness.h) counts every helper run that reached its fault
  point; each fixture adds a per-check hook that books the check's faults as recovered or not (QtTest's failed flag) and
  writes one record `fixture injected recovered` into `<build>/fault-tally/` at the end. A CMake script check reads the
  five records, prints per fixture and total "recovered R of injected I" with the label, and fails on a missing record,
  injected 0 or recovered below injected. CTest fixtures order it: a clean step, the five fault fixtures, the tally.

## Technical Context

**Language/Version**: C++20 (core and tests), CMake script for the tally
**Primary Dependencies**: orchestration (IngestScope, runParallelBatch), workspace service, fault harness (Qt test side)
**Storage**: tally records in the build folder only
**Testing**: `tests/workspace/locality/locality_check.cpp` (mg_core_tests), CTest `backlog.cap_0392.ac01_locality_count`;
`tests/fault/fault_tally.cmake`, CTest `backlog.cap_0392.ac01_fault_recovery_tally`
**Target Platform**: Windows x64 of record; Linux and macOS same code
**Project Type**: desktop application with a Qt-free core
**Performance Goals**: locality check under 10 s; the tally adds under 1 s to the existing fault fixtures
**Constraints**: mg_core stays Qt-free; no change to what the fault fixtures check
**Scale/Scope**: 1 header + 1 source in core, 1 core test, 6 test files touched for the tally, 1 CMake script

## Constitution Check

*GATE: passed before research and again after design.*

- Qt-free core: the locality measure is in mg_core with no Qt; the Qt side stays in tests.
- No overclaiming: both outputs say "secondary by-construction measure, not a quality or user-outcome claim".
- Tests keep their checks; the tally only books outcomes.

No violation to justify.

## Project Structure

```text
include/midigenesis/orchestration/locality.h      new
src/orchestration/locality.cpp                     new
tests/workspace/locality/locality_check.cpp        new
tests/workspace/CMakeLists.txt                     registration
tests/fault/fault_harness.h                        tally counters and record writer
tests/fault/test_crash_*.cpp (5)                   per-check booking and record
tests/fault/fault_tally.cmake                      new tally check
tests/fault_injection.cmake                        clean step, fixtures, tally registration
```

## Complexity Tracking

None.
