# Implementation Plan: The Qt-free core is guarded at configure time too (MG-2959)

**Branch**: `feat/done-main-0102` | **Date**: 2027-01-02 | **Spec**: [spec.md](spec.md)

## Summary

Nothing is built. The configure guard and its separate fixture exist; this plan names the lines that prove it.

## Technical Context

CMake script test that configures a small project without a compiler, once per case. No new file, option, stored data or
contract, so there is no research.md, data-model.md or contracts folder. No risk area.

## Constitution Check

II and III (core without Qt and network): this is their guard, unchanged. V: only tests that ran are named. Pass.

## What proves each requirement

| Requirement | Test | Where |
|---|---|---|
| FR-001, FR-002 | `build.qt_free_core_guard` | `cmake/MidiGenesisQtFreeGuard.cmake` (`mg_assert_qt_free`); each case expects the full chain as text |
| FR-003 | `build.qt_free_core_guard` | `tests/cmake/qt_free_guard_test.cmake`: `clean`, 5 Qt cases, 3 network cases; fixture `tests/fixtures/qt_free_guard` |
| FR-004 | `governance.qt_free_core`, `governance.qt_free_core_selftest` | `tests/repo_check/batches/r6-272.cmake` |

Commit: aa41016bba (guard, fixture and include check).

Gate 43 (run 20270102T033636Z at e684946632, `.autonomy/evidence/MG-1807/20270102T033636Z/test-product.log`): tests 6, 4089
and 4090 passed.

## Project Structure

`specs/2959-mg-2959-additions-mg-848-pcps/`: spec.md, plan.md, quickstart.md, tasks.md, checklists/. No source file changes.
