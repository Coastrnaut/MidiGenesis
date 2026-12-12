# Implementation Plan: Parallel role merge reports harmonic-context conflicts (MG-1237)

**Branch**: `feat/mg-1237-1276-parallel-roles` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Extend the MG-373 single-writer merge in `runParallelBatch` with a harmonic-context rule: after the footprint overlap
rule, a generation result that shares a bar with an earlier merged result is held back as a `context_stale` conflict
when either result changes harmonic context (harmony/form role or explicit declaration) and the dependent side is not
percussion-only. Job reports gain a conflict kind and the shared bars; the digest covers them only when set.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)
**Primary Dependencies**: mg_core only (orchestration, workspace); no Qt, no network
**Storage**: unchanged (MG-363 candidates in the workspace store)
**Testing**: CTest `core.parallel_role_context_stale` (new, mg_core_tests program), `core.parallel_roles_standalone` (unchanged)
**Target Platform**: Windows x64 of record; Linux and macOS development
**Project Type**: desktop app with Qt-free core library
**Performance Goals**: no measurable change; the check is O(jobs^2 x bars) on at most 16 workers' results
**Constraints**: deterministic single-writer order; existing digests unchanged when no context conflict
**Scale/Scope**: one source file, one header, one test program

## Constitution Check

- I Native toolchains: C++/CMake only. PASS
- II Offline deterministic core: Qt-free, no network, deterministic plan order. PASS
- III Optional integrations: no provider change; mock providers in tests. PASS
- IV MIDI correctness: no MIDI writing change. PASS
- V Test-first: AC tests with a planted failure (check switched off). PASS
- VI Honest claims: findings are reported conflicts, not quality judgements. PASS
- VII Provenance: stale results are kept as candidates with their provenance. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

```text
include/midigenesis/orchestration/parallel_roles.h   # RoleJob.harmonicContext, JobReport.conflictKind/contextBars, ParallelOptions.contextCheck
src/orchestration/parallel_roles.cpp                  # context rule in the single writer
tests/workspace/parallel_context/context_stale_check.cpp   # new test program
tests/workspace/CMakeLists.txt                        # registration core.parallel_role_context_stale
```

**Structure Decision**: extend the existing MG-373 module; no new module.

## Complexity Tracking

None.
