# Implementation Plan: MG-3485 edit comparison lists notes, notation and expression apart

**Branch**: `feat/r7-g091-export` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A pure comparison of two revisions' scores that sorts every difference into one of three lists: notes, notation and
expression. Notes are matched by stable id (as MG-383). It sits beside the MG-383 version diff in the workspace module and
does not change it.

## Technical Context

**Language/Version**: C++20 (MSVC, warnings as errors)
**Primary Dependencies**: mg_core (core/score, core/time); no Qt, no network, no files
**Storage**: none
**Testing**: CTest, driver `tests/core_standalone/mg3485_three_list_check.cpp`, tests `backlog.mg3485.ac01`, `backlog.mg3485.ac02`
**Target Platform**: Windows x64 (Linux/macOS build the same code)
**Project Type**: library (mg_core)
**Performance Goals**: linear in notes plus a sort; no measurable cost for songs of thousands of notes
**Constraints**: deterministic sorted output; Qt-free
**Scale/Scope**: one function, one header

## Constitution Check

- Qt-free core: new files in src/workspace (mg_core). PASS
- Offline default: no provider, no network. PASS
- Preserve hashes: no existing output changes (SC-003). PASS
- Spec Kit workflow: this folder. PASS

## Project Structure

```text
include/midigenesis/workspace/three_list_diff.h   new: ListEntry, ThreeListDiff, compareThreeLists
src/workspace/three_list_diff.cpp                 new
tests/core_standalone/mg3485_three_list_check.cpp new
tests/core/CMakeLists.txt, tests/governance/gate_core_step/core-step-dropped-tests.tsv
```

**Structure Decision**: beside version_diff.h (same module, same identity rules), a separate file so MG-383 stays as it is.

## Complexity Tracking

None.

## Post-design Constitution Check

Re-checked after data-model.md and the contract: PASS on every row.
