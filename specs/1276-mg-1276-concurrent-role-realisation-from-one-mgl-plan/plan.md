# Implementation Plan: Concurrent role realisation from one MGL plan (MG-1276)

**Branch**: `feat/mg-1237-1276-parallel-roles` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

New Qt-free orchestration module `concurrent_realisation`: compile the MGL plan (mgl::parseText + mgl::compile), clear
every track's notes to form the base, refuse non-mock providers before any send, then run two arms in an in-memory
workspace (MemoryWorkspaceStore + WorkspaceService): the concurrent arm as one MG-373 parallel batch with one job per
track (independent TaskGraph tasks), the single arm as one whole-song job. Each job sends one request through
SharedBudgetProvider and ingests the reply as an mg.role.result/1 document. Each arm is scored per track (notes,
MG-742 chord-tone time share) and checked with MG-745 semanticFindings against the base.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core: mgl parser/compiler, orchestration (parallel_roles, result_ingestion, task_dag),
workspace (memory store, service, merge_conflicts), analysis (metric_registry); no Qt, no network
**Storage**: in-memory workspace per run; nothing written to disk
**Testing**: CTest `core.concurrent_realisation` with fixture `tests/workspace/fixtures/concurrent_realisation_plan.mgl`
**Target Platform**: Windows x64 of record; Linux, macOS development
**Project Type**: desktop app with Qt-free core
**Performance Goals**: under 1 s for the 3-track synthetic plan
**Constraints**: mock providers only; 0 sends on refusal and dry plan; deterministic digest
**Scale/Scope**: one header, one source, one fixture, one test program

## Constitution Check

- I PASS. II PASS (offline, deterministic). III PASS (refuses non-mock providers; no paid run). IV PASS.
- V PASS (planted clash proves the merge check runs; planted non-mock provider proves the refusal).
- VI PASS (scores are descriptors, not quality claims). VII PASS.

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/orchestration/concurrent_realisation.h
src/orchestration/concurrent_realisation.cpp
tests/workspace/concurrent_realisation/concurrent_realisation_check.cpp
tests/workspace/fixtures/concurrent_realisation_plan.mgl
tests/workspace/CMakeLists.txt   # core.concurrent_realisation
```

**Structure Decision**: library function only (spec clarification); a CLI or study wiring is a later feature.

## Complexity Tracking

None.
