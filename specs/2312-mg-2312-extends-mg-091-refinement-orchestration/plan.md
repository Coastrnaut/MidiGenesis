# Implementation Plan: Refinement trace and rule contracts (MG-2312)

**Branch**: `feat/r7-g136-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`evo::evolve` (src/evolution/evolution.cpp) gains two read-only and opt-in additions. The trace: when a generation
replaces the best, append an entry with the note delta of the previous best and the new best (by stable note id) and the
new best's lineage; no random draws, so the seeded run is unchanged. The rules: `EvolutionConfig::rules` (empty by
default); when set, every scored song (the first batch after `generateBatch` and every child before scoring) is checked,
repaired once when a repair exists, checked again, and a song that still fails gets the lowest score and a logged first
counterexample. Without rules no code path changes.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core evolution (MG-087..MG-091)
**Storage**: none
**Testing**: `mg_core_tests` program `refinement_trace_check` (modes `trace` = `backlog.r8_039.ac01`, `rules` =
`backlog.r8_039.ac02`); unchanged `test_evolution` (MG-091, Qt test) and the evolution suite
**Target Platform**: Windows x64, Linux, macOS
**Project Type**: library change in mg_core
**Constraints**: seeded runs unchanged without rules; no Qt, network or provider
**Scale/Scope**: two edited files, one new check program

## Constitution Check

- Qt-free, offline core: PASS. Determinism (no new random draws): PASS. Preserve fixture hashes (no default change): PASS.
- Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/evolution/evolution.h   (NoteDelta, RefinementTraceEntry, Counterexample, RuleContract; config and report fields)
src/evolution/evolution.cpp                 (noteDelta, verify/repair, trace)
tests/core_standalone/refinement_trace_check.cpp   (new)
tests/core/CMakeLists.txt, tests/governance/gate_core_step/core-step-dropped-tests.tsv
```

## Complexity Tracking

None.
