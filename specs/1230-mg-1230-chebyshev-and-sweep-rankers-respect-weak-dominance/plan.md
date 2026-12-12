# Implementation Plan: Chebyshev and sweep rankers respect weak dominance

**Branch**: `feat/mg-1230-1257-ranking-auto` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1230-mg-1230-chebyshev-and-sweep-rankers-respect-weak-dominance/spec.md`

## Summary

The MG-647 Chebyshev order (`score asc, none last, more resolved first, id asc`) breaks exact score ties without looking
at dominance, so B=(0.5,0.5) beats A=(0.5,0.9). The fix adds one step to the shared per-vector order used by both the
Chebyshev ranker and every sweep vector: inside each group of exactly equal scores, a stable dominance-respecting pass
emits, at each step, the first remaining member (in the old order) that no other remaining member dominates. Groups
without a dominance pair are emitted in the old order, so MG-647 results are unchanged. No score changes (no
augmentation term), no new JSON keys.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang presets)

**Primary Dependencies**: mg_core only (`src/analysis/ranking.cpp`, `include/midigenesis/analysis/ranking.h`)

**Storage**: N/A

**Testing**: CTest; new Qt-free check `core.r8_rank_weak_dominance` (tests/core_standalone/r8_rank_weak_dominance_check.cpp);
regression: `core.r6_chebyshev`, `core.r6_unknown_policy`, `core.r6_objective_conflict`, `core.ranking*`

**Target Platform**: Windows x64 (record), Linux and macOS dev

**Project Type**: library (mg_core analysis) used by the studio CLI `rank`/`select` commands

**Performance Goals**: tie groups are small; the pass is O(g^2 * m) per tie group of size g, well inside the existing
O(n^2 m) dominance matrix of rankCandidates

**Constraints**: Qt-free, deterministic, offline; selection JSON `mg.selection.v1` unchanged

**Scale/Scope**: one function in ranking.cpp, header comment, one new check

## Constitution Check

- I Native toolchains: C++/CMake only. PASS
- II Local-first deterministic core: mg_core change, no Qt, no network, deterministic order. PASS
- III Modular engines: the rankers stay selectable; Pareto and composite untouched. PASS
- IV MIDI correctness: not affected. PASS
- V Test-first evidence: new check with planted failures for each AC; MG-647 checks as regression. PASS
- VI Honest quality: rankers still describe closeness to stated preferences, not musical quality. PASS
- VII Provenance/licence: no external material. PASS

Post-design re-check: PASS (no new dependency, no schema change).

## Project Structure

### Documentation (this feature)

```text
specs/1230-mg-1230-chebyshev-and-sweep-rankers-respect-weak-dominance/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/ranker-dominance.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/ranking.h      # ranker description: dominance tie-break
src/analysis/ranking.cpp                    # chebyshevOrder: dominance pass over exact-score tie groups
tests/core_standalone/r8_rank_weak_dominance_check.cpp   # new check (AC-1..AC-3, planted failures)
tests/core/CMakeLists.txt                   # registers core.r8_rank_weak_dominance
```

**Structure Decision**: existing mg_core analysis module; test beside the MG-647 checks in tests/core_standalone.

## Complexity Tracking

None.
