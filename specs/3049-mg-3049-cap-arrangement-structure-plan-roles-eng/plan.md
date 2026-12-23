# Implementation Plan: Plan roles kept through the plan-to-MGL migration (MG-3049)

**Branch**: `feat/r7-g134-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A guard check, `mgl.plan_roles_migration`, builds the planner's plan for "slow hymn with choir chords" (MG-3321), adds
a planted harmonic map per section, runs the plan-to-MGL migration (`mgl::migrateJson`, step
round1_song_plan_to_mgl1), loads (`mgl::fromJson`) and compiles (`mgl::compile`) it, and checks that every section's
chords, the chords track's role and instrument, and the choir program survive. A shared comparison function judges a
migrated document against its plan, so the planted losing documents (dropped harmony, reordered harmony, dropped
instrument, changed role) are rejected by the same rule. A product change is made only if the check finds a loss, and
then only in the migration step of src/mgl/format.cpp (not a grammar file; named as a shared file).

## Technical Context

**Language/Version**: C++20 | **Dependencies**: mg_core (ai planner, MGL migrate/load/compile, theory instruments)
**Testing**: CTest `mgl.plan_roles_migration` (mg_core_tests program `plan_roles_migration_check`)
**Constraints**: offline, deterministic (seed 3), Qt-free; stored plans and MGL unchanged (FR-005)

## Constitution Check

- Qt-free core: test links mg_core only. PASS. Offline: no provider. PASS.
- MGL preserved: no grammar change; any fix limited to the migration step, with existing migration tests kept. PASS.

## Project Structure

```text
tests/core_standalone/plan_roles_migration_check.cpp   # new check program
tests/core/CMakeLists.txt                              # registration (shared)
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # one sorted row (shared)
src/mgl/format.cpp                                     # only if a loss is found (migration step)
```

## Complexity Tracking

None.
