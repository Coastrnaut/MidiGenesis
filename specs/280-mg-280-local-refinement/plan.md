# Implementation Plan: MG-280 Local refinement

**Branch**: `worktree-agent-aa0a7f043a17cf4b0` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `include/midigenesis/evolution/local_refinement.h` and Qt-free `src/evolution/local_refinement.cpp`:
`refine(start, cfg, score, objectives, constraint, cancel)` with four methods (hill climbing, bounded beam,
simulated annealing, Pareto acceptance). The move set is the MG-277 catalog restricted to the configured region,
so locks and out-of-region material are preserved by construction. A per-proposal audit compares material
outside the region with the start, and an optional hard constraint gates acceptance. Deterministic per seed.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core: MG-277 `applyMutation`, `resolveMutationRegion`, catalog; core Json (state keys), Random, Result

**Storage**: none

**Testing**: QtTest `test_local_refinement`: dominance oracle; known separable objective (target pitch 67 on region lead notes, locked notes fixed, exact optimum); annealing T0 = 0 identical to hill climbing; annealing accepts worsening; beam bound and optimum; Pareto archive non-dominated; constraint and locks; typed errors

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: 800 to 1 500 proposals on an 8-bar fixture in well under a few seconds in Debug

**Constraints**: proposal budget 1..1 000 000, beam width and expansions 1..256, Pareto archive <= 64

**Scale/Scope**: 1 header, 1 source, 1 test, docs section

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass |
| III Modular engines | Pass: evolution-only; objectives supplied by the caller |
| IV Locks | Pass: moves only through MG-277; outside-region audit |
| V Test-first | Pass: red log `.autonomy/evidence/MG-280/red-phase-build.log` |
| VI Honest quality | Pass: optimizes only the supplied objective; no musical claim |
| VII Provenance | Pass: independent implementations of textbook methods (research.md) |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/evolution/local_refinement.h
src/evolution/local_refinement.cpp
tests/unit/test_local_refinement.cpp
docs/evolution/mutation-catalog.md   # + local refinement section
```

## Complexity Tracking

None.
