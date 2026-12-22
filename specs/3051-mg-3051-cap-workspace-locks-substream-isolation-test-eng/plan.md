# Implementation Plan: Regeneration stream isolation test (MG-3051)

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A test feature for the scoped regeneration route (include/midigenesis/generators/edit.h `regenerateRegion`,
`proposeRegeneration`). src/generators/edit.cpp builds `RandomStream root(spec.seed)` (~line 613) and gives each regenerated
track `root.substream("regen:" + std::to_string(id))` (~line 646), where `id` is the track's StableId, so names should not
enter. A new Qt-free program `regen_isolation_check` proves it on a planted song: rename cases, reseed cases, the
one-track-versus-two-tracks case, and a planted name-keyed regeneration (a test-local wrapper that derives the seed from the
track name, `seed ^ fnv1a(name)`) that the oracle must reject. Product code changes only if a case fails; then the fix goes in
edit.cpp, keyed by id, with the existing regeneration tests as the guard.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `edit::RegenSpec`, `edit::regenerateRegion`, `edit::proposeRegeneration` (generators/edit.h); `Composition`, `Track`, `Section` (core/score.h)

**Storage**: none

**Testing**: CTest; tests/core_standalone/regen_isolation_check.cpp registered in tests/regen_scope.cmake beside `regen_scope_core_check`

**Target Platform**: Windows x64 record; Linux and macOS build

**Project Type**: mg_core tests (product change only on a finding)

**Performance Goals**: a few regenerations of 4 bars

**Constraints**: Qt-free, offline, native engines; existing regeneration tests unchanged

**Scale/Scope**: one test program, one cmake file

## Constitution Check

- I/II: mg_core only, deterministic seeds. PASS.
- III: no provider. PASS.
- V/VI: the planted name-keyed variant must fail the oracle, so the oracle is shown to discriminate. PASS.
- Studio 2.0: stored projects unchanged (FR-005). PASS.

Re-check after design: PASS.

## Project Structure

```text
tests/core_standalone/regen_isolation_check.cpp
tests/regen_scope.cmake                 # backlog.mg_3051.* registration
src/generators/edit.cpp                 # only if a case finds a name dependence
```

## Splits

None.

## Complexity Tracking

None.
