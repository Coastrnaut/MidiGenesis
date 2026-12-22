# Implementation Plan: Three-way cost attribution and a cost per completed attempt (MG-2520)

**Branch**: `feat/r7-g003-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A pure function `costAttribution(const CostTokenView&)` in the MG-463 core view splits the counted cost by each row's
cost source (reported-usage estimate, reservation estimate, unknown count; released rows excluded) and divides the
priced total by the completed attempts (state completed, no failure code), marking a lower bound when any counted row
has an unknown cost. `costTokenView` itself, the GUI panel and the studio audit export (slot 5) are unchanged.

## Technical Context

**Language/Version**: C++20 (MSVC)
**Primary Dependencies**: mg_core (`workspace/cost_token_view`)
**Storage**: none (reads an already built view)
**Testing**: CTest; `backlog.r8_247.ac01` (attribution) and `backlog.r8_247.ac02` (denominator), program
`mg2520_cost_attribution_check` with a mode argument; rows built by hand, no store
**Target Platform**: Windows x64 (Linux/macOS dev platforms build the same sources)
**Project Type**: desktop application with a Qt-free core
**Performance Goals**: n/a
**Constraints**: mg_core Qt-free, network-free; no GUI or audit-export change
**Scale/Scope**: one struct, one function, one check program

## Constitution Check

- II Qt-free core. PASS
- Unknown costs never zero (MG-463 rule kept): counted separately, and the per-attempt figure is a lower bound. PASS
- V Honest verification: the planted two-bucket fold fails the same checks. PASS
- Goldens: none change. PASS

## Project Structure

```text
include/midigenesis/workspace/cost_token_view.h          # CostAttribution, costAttribution
src/workspace/cost_token_view.cpp                         # implementation
tests/core_standalone/mg2520_cost_attribution_check.cpp   # ac01 / ac02
tests/privacy_provider.cmake                              # registration
```

## Complexity Tracking

None.

## Results

- Built mg_core_tests. Targeted run after `git merge main` (19/19 passed): backlog.r8_247.ac01, backlog.r8_247.ac02,
  core.cost_token_view, governance checks.
- Planted fault caught: the MG-463 two-bucket fold fails the bucket assertions. Analysis I1 and C1 folded into the checks.
- Goldens: none changed. Split proposed: quality alignment and the cost panel line (GUI; studio audit export untouched).
