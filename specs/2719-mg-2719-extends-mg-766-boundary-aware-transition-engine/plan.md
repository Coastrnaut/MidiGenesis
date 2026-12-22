# Implementation Plan: MG-2719 regenerated spans know their place in the form

**Branch**: `feat/r7-g057-evaluation` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Selective regeneration (MG-1059, `regenerateRegion`) gets an opt-in `formAware` flag. A new Qt-free unit
(`include/midigenesis/generators/regen_form.h`, `src/generators/regen_form.cpp`, namespace `mg::edit`) finds the
section holding the span start, builds the MG-673 position-in-form cue (index, count, declared tension, no cadences)
for the engine input, decides whether the span end is a named boundary with a following section, and, when it is,
runs the passed MG-766 step `tr::applyBoundaryTransition` on the fresh notes of each regenerated track. The report
gains `formSection`, `formNext` and `formBoundary`. Flag off: no code path changes.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets) · **Primary Dependencies**: mg_core only (no Qt)
**Storage**: none (in-memory Composition) · **Testing**: CTest, `mg_core_tests` test program
`mg2719_regen_form_check` (backlog.r8_446.ac01, ac02) and the cmake held-out guard (backlog.r8_446.ac03)
**Target Platform**: Windows x64 (Linux/macOS dev builds unaffected) · **Project Type**: library + tests
**Performance Goals**: one extra pass over the fresh notes per track (negligible)
**Constraints**: flag off byte-identical; no random draws in the step; no held-out measure; no metric registry change
**Scale/Scope**: ~150 lines of product code, ~250 lines of test

## Constitution Check

- Qt-free core (Principle I): new files are in src/generators (mg_core) and include no Qt header. PASS
- Determinism and preserved fixtures: flag default off, no golden changes; same seed gives same result. PASS
- Locks and transactions: shaping runs on the fresh notes after the protection filter, before the existing
  post-check (`checkScopedResult`), so locked/protected notes cannot move. PASS
- Held-out discipline (E17/E29): the new sources join tier A of governance.r6_boundary_transition_heldout,
  `src/generators/edit.cpp` joins tier B. PASS
- Spec Kit for MG ids: this folder. PASS

## Project Structure

```text
include/midigenesis/generators/regen_form.h     new: RegenFormPosition, regenFormPosition(), shapeRegenBoundary()
src/generators/regen_form.cpp                   new
include/midigenesis/generators/edit.h           RegenSpec::formAware; RegenReport::formSection/formNext/formBoundary
src/generators/edit.cpp                         wiring (cue into StrategyInput; shaping of the fresh notes)
tests/core_standalone/mg2719_regen_form_check.cpp   new test program (ac01, ac02)
tests/core/CMakeLists.txt                       registrations backlog.r8_446.ac01..ac03
tests/r6/boundary_transitions/heldout_check.cmake   tier lists extended (shared, small)
tests/governance/gate_core_step/core-step-dropped-tests.tsv   rows if dropped by the core filter (shared)
```

## Complexity Tracking

None.
