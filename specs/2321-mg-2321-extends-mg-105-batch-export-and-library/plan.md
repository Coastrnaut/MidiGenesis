# Implementation Plan: Batch export keeps each take's origin and index (MG-2321)

**Branch**: `feat/r7-g090-export` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2321-mg-2321-extends-mg-105-batch-export-and-library/spec.md`

## Summary

`runBatchExport` (MG-105) records, for every queued take, its 0-based take index and its origin (queued name and seed)
in the outcome, and tags the library entry it adds with `take:<i>` and `origin:<name>`. The export itself is unchanged,
so each take's full-song MIDI equals a single export of the same request; the new test proves both.

## Technical Context

**Language/Version**: C++20, Qt 6 (the library is Qt code, src/qt)

**Primary Dependencies**: Qt Core, Sql, Concurrent (already used); no new dependency

**Storage**: the existing SQLite library (schema version 2; tags column already present)

**Testing**: QtTest program `test_mg2321_batch_take_origin` in mg_qt_tests (glob in tests/qt/CMakeLists.txt), CTest
alias `backlog.r8_048.ac01`; regression `test_playback_library`

**Target Platform**: Windows x64 of record; Linux and macOS dev

**Project Type**: desktop app (Qt library layer over the Qt-free core)

**Performance Goals**: none new (a few string tags per entry)

**Constraints**: MIDI bytes unchanged; schema unchanged; mg_core untouched (Qt-free rule holds)

**Scale/Scope**: about 20 changed lines in library.h/.cpp, one new test file, one CTest alias

## Constitution Check

- I Native toolchains: C++/CMake/Qt, no new tool. PASS
- II Offline deterministic core: core untouched; export bytes unchanged. PASS
- IV Verified MIDI correctness: test compares MIDI bytes with a single export. PASS
- V Proportionate verification: one targeted QtTest plus the existing one. PASS
- VI/VII: no claims; provenance of takes improved. PASS

Post-design re-check: PASS.

## Project Structure

```text
specs/2321-mg-2321-extends-mg-105-batch-export-and-library/  plan, research, data-model, contracts/batch-outcome.md, quickstart, tasks
include/midigenesis/qt/library.h     # BatchOutcome: takeIndex, originName, originSeed
src/qt/library.cpp                   # set them first for every item; tags on the library entry
tests/qt/qt/test_mg2321_batch_take_origin.cpp   # new QtTest (picked up by the glob)
tests/qt/CMakeLists.txt              # CTest alias backlog.r8_048.ac01
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # only if the gate core filter needs rows (Qt tests are not in the core build)
```

**Structure Decision**: existing Qt library module and Qt test folder.

## Complexity Tracking

None.
