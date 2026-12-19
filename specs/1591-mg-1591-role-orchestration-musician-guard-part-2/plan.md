# Implementation Plan: Optional tasks with a planned fallback (MG-1591)

**Branch**: `feat/w1-g025-roles` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

Extend the Qt-free task graph (`include/midigenesis/orchestration/task_dag.h`, `src/orchestration/tasks/task_dag.cpp`):
`PlannedTask` gains `optional` and `fallback`; `addTask` validates them (`orch.dag.fallback`); JSON writes them only when
set; `readyTasks` treats a cancelled optional prerequisite as satisfied and reports fallback uses, and gives each blocked
entry a reason; a new `checkCanStart` refuses with `orch.dag.blocked`. A core check program covers the acceptance.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core only (Qt-free) | **Storage**: none (plan JSON in memory)
| **Testing**: `mg_core_tests optional_task_fallback_check` registered as `backlog.cap_0215.ac02_optional_task_fallback`
| **Target Platform**: Windows x64 of record | **Project Type**: library | **Constraints**: plans without optional tasks
serialize unchanged | **Scale/Scope**: 2 source files, 1 check

## Constitution Check

- Qt-free core: only mg_core files change. PASS.
- Determinism and historical hashes: JSON unchanged when no task is optional. PASS.
- Honest outcomes: blocked moves always give a reason. PASS.

## Project Structure

```text
include/midigenesis/orchestration/task_dag.h
src/orchestration/tasks/task_dag.cpp
tests/core_standalone/optional_task_fallback_check.cpp
tests/orchestration.cmake (or the cmake file that registers task_dag tests)
```

**Structure Decision**: extend the existing task graph module.

## Complexity Tracking

None.
