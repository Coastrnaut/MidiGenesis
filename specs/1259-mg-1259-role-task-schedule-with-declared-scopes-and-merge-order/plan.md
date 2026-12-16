# Implementation Plan: Role-task schedule with declared scopes and merge order (MG-1259)

**Branch**: `feat/mg-1237-1276-parallel-roles` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

New Qt-free module `role_schedule` in orchestration: a `RoleSchedule` of entries (key, role, tracks, bars, merge
position), `validateRoleSchedule` (pure refusals), `runScheduledBatch` (validate + match jobs, then call the MG-373
`runParallelBatch` with jobs in merge order and declared scopes) and the plan card (`roleScheduleCard` text lines and
JSON). No job work runs before validation passes, so a refusal makes 0 provider calls.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core orchestration (parallel_roles, result_ingestion, task_dag); no Qt, no network
**Storage**: none new (the batch stores candidates as MG-373 does)
**Testing**: CTest `core.role_task_schedule` (new)
**Target Platform**: Windows x64 of record; Linux, macOS development
**Project Type**: desktop app with Qt-free core
**Performance Goals**: O(n^2) pair check over at most 16 entries
**Constraints**: refusal strictly before any job work
**Scale/Scope**: one new header, one new source, one test program

## Constitution Check

- I PASS (C++/CMake). II PASS (Qt-free, deterministic). III PASS (mock providers only; fewer wasted calls).
- IV PASS (no MIDI change). V PASS (AC tests with planted failure: same jobs without the schedule spend 2 calls).
- VI PASS. VII PASS.

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/orchestration/role_schedule.h
src/orchestration/role_schedule.cpp
tests/workspace/role_schedule/role_schedule_check.cpp
tests/workspace/CMakeLists.txt     # core.role_task_schedule
```

**Structure Decision**: a separate module on top of MG-373 so the parallel batch keeps its contract; GUI panels
(role_task_cards_panel) are out of scope (spec Assumptions).

## Complexity Tracking

None.
