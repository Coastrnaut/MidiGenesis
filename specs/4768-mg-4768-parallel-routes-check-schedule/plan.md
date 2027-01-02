# Implementation Plan: Overlapping role tasks are refused before any paid call, on every route (MG-4768)

**Branch**: `feat/mg-4766-4768-unwired` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

`validateRoleSchedule` (MG-1259) is called only by `runScheduledBatch`, which has no caller in the product. Every route
whose tasks may write ends in `runParallelBatch`, so the check moves there. (The composer session's analysis roles run side by side without it,
src/orchestration/coordinator.cpp; they only read, offline.) The whole-song workflow runs several batches one after the other; it also checks all its windows
together before it stores the first draft.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: `validateRoleSchedule`, `runParallelBatch` (MG-373), `runFullSongWorkflow` (MG-375),
`runConcurrentRealisation` | **Storage**: none | **Testing**: CTest, Qt-free check program with counting mock providers | **Target Platform**:
Windows x64 first; no platform code | **Project Type**: library | **Performance Goals**: comparison of pairs, a few hundred windows at most |
**Constraints**: a song without overlapping windows is composed byte for byte as before | **Scale/Scope**: four source files

## Constitution Check

- I Platforms: plain C++20. PASS.
- II Qt-free core: only mg_core changes. PASS.
- III Offline, consent, cost: the change can only stop requests, never add one; mocks only in tests. PASS.
- V Honest verification: one planted pair per route, and the check removed must turn each test red. PASS.
- Workspace: a refusal stores nothing. PASS.
- Re-check after design: no violation.

## Project Structure

```text
include/midigenesis/orchestration/parallel_roles.h      # ParallelOptions::allowDeclaredOverlap; the new refusal in the comment
src/orchestration/parallel_roles.cpp                    # the check after the existing refusals
include/midigenesis/orchestration/full_song_workflow.h  # FullSongOptions::planWindows (test seam)
src/orchestration/full_song_workflow.cpp                # all windows checked first; ringing windows go to a later batch
include/midigenesis/orchestration/concurrent_realisation.h, src/orchestration/concurrent_realisation.cpp   # declaredScope (test seam)
tests/workspace/role_schedule/mg4768_overlap_routes_check.cpp   # three routes, tails, shipped styles
tests/core_standalone/parallel_roles_check.cpp, tests/workspace/role_schedule/role_schedule_check.cpp   # declare their overlap
```

**Structure Decision** (FR-001): one check at the one place all routes pass, so that a run added later is checked too, plus one early check where a route pays for several batches.
