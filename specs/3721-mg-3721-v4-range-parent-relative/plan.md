# Implementation Plan: v4 target check range gate is parent-relative

**Branch**: `feat/mg-3716-3718-v4-gates` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3721-mg-3721-v4-range-parent-relative/spec.md`

## Summary

The range fault family keeps counting (lane, bar) cells for the located `faults` list and the song-level row of a single
song. A new per-lane summary (out-of-range note count and largest margin) is computed for both songs of an edit, and the
v4 range row of `target check` and `editGates` compares those summaries: more notes or a larger margin in any lane
fails, anything else passes. The v1 row and `target score` keep the absolute row.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: mg_core only (analysis, theory instrument ranges); no Qt

**Storage**: N/A

**Testing**: CTest `analysis.fault_range_parent_relative` (mg_core_tests `v4_target_check range_parent`); the existing
`analysis.fault_*` tests and `cli.fault_check` as regression guards

**Target Platform**: Windows x64 of record; Linux and macOS development platforms

**Project Type**: library + CLI

**Performance Goals**: one extra pass over the notes of each song; negligible

**Constraints**: Qt-free core; deterministic reports; rules format unchanged; graded scores unchanged

**Scale/Scope**: two source files, one header, one test case, one CMake line

## Constitution Check

- I. Native toolchains: C++ and CMake only. Pass.
- II. Local-first, deterministic core: no I/O added; lanes are visited in name order. Pass.
- III. Modular engines: change stays inside `mg::analysis::target`. Pass.
- IV. Verified MIDI correctness: planted notes with known margins test each branch. Pass.
- V. Proportionate verification: one targeted test plus the existing gate tests; v1 rescore identical. Pass.
- VI. Honest quality claims: an edit-gate correction; no score claim. Pass.
- VII. Provenance and license: synthetic test songs only. Pass.

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/3721-mg-3721-v4-range-parent-relative/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/range-gate.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/v4_target.h   # LaneRange, rangeByLane
src/analysis/v4_target_faults.cpp          # per-lane summary next to rangeFaults (same bounds lookup)
src/analysis/v4_target.cpp                 # parentRows range row; songRows keeps a parent-relative row
tests/analysis/v4_target_check.cpp         # case range_parent
tests/analysis/CMakeLists.txt              # analysis.fault_range_parent_relative
```

**Structure Decision**: existing single-project layout; no new files in src/.

## Complexity Tracking

None.
