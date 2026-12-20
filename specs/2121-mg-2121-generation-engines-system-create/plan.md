# Implementation Plan: Documented tie-break for equal-cost melody routes

**Branch**: `feat/g-engines-2` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

`solveMinCost` (src/generators/melody_search.cpp) keeps, for each cell and pitch, the continuation with the smallest
cost; on an exactly equal cost it now keeps the continuation with the lower next pitch (compared by value), and the
starting pitch is chosen the same way. Backward induction then returns the lowest equal-cost line compared position by
position (contract: [contracts/tie-break.md](contracts/tie-break.md)). Existing callers build ascending candidate lists,
where "first strictly smaller wins" already kept the lower pitch, so their output is byte-identical. `anchoredMelody`
gets a trailing `double noise = 0.5` argument (header and definition), used by both solve passes; 0 selects the exact
route. With noise 0 the solver draws no random numbers, so the seed cannot settle a tie. The header comments state the
rule. A Qt-free check `tie_break_route_check` covers the planted ties, the exact anchored route and moved anchors.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: `mg_core` (melody search, anchored melody, catalogue fixture
input) | **Storage**: none | **Testing**: `tie_break_route_check` (CTest
`backlog.cap_0504.ac01_documented_tie_break_route`, `tests/generators/CMakeLists.txt`, pass text
`tie_break_route_check: OK`, timeout 300) plus the existing melody-search and anchor checks (`core.melody` family,
`backlog.cap_0180.ac03_melody_keeps_anchor_notes`) for byte identity | **Target Platform**: Windows x64 of record, Linux
and macOS dev | **Project Type**: library | **Constraints**: deterministic, Qt-free, outputs of existing callers
unchanged | **Scale/Scope**: one solver, one entry point

## Constitution Check

| Principle | Status |
|---|---|
| I. Native toolchains | Pass |
| II. Local-first, deterministic core | Pass: rule removes the last listing-order dependence; Qt-free |
| III. Modular engines | Pass: no registry or engine metadata change |
| IV. MIDI correctness | Pass: anchors kept exactly (checked) |
| V. Proportionate verification | Pass: one planted check plus existing goldens for byte identity |
| VI. Honest claims | Pass: the rule is stated where the solver is documented |
| VII. Provenance | Pass |

Post-design re-check: Pass.

## Project Structure

```text
include/midigenesis/generators/melody_search.h      rule comment, noise argument on anchoredMelody
src/generators/melody_search.cpp                    tie-break in solveMinCost, noise in anchoredMelody
tests/core_standalone/tie_break_route_check.cpp     new check
tests/generators/CMakeLists.txt                     registration
tests/governance/gate_core_step/core-step-dropped-tests.tsv   one row
```

## Complexity Tracking

None.
