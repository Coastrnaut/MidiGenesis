# Implementation Plan: MG-2383 bounded oracle coverage and distinct Markov sets

**Branch**: `feat/r7-g060-evaluation` (feature `2383-mg-2383-extends-mg-222-constrained-melody-search`) | **Date**: 2026-12-22 |
**Spec**: [spec.md](spec.md)

## Summary

Two additions beside MG-222/MG-2287, both new functions with no change to existing ones: (1) a fixed bounded space of
2,064 small melody problems and a brute-force feasibility oracle in the MG-222 search module, used by a test that runs
the exact check and all six MG-222 solvers over the whole space; (2) a Markov set distinctness report in the generators
API (beside trainMarkov/sampleMarkov) naming shared corpus/expectation sequences, walks copying corpus windows and walks
equal to expectation sequences.

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang on Linux and macOS)

**Primary Dependencies**: mg_core generators only; no Qt, no network

**Storage**: none

**Testing**: CTest `backlog.r8_110.ac01` = `mg_core_tests mg2383_search_oracle_check ac01`; regressions: `test_melody_search`,
`backlog.r8_014.*`

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: library (Qt-free core)

**Performance Goals**: the whole-space run (2,064 problems x 7 checks, at most 6^3 assignments each) finishes in under 10 s
Release

**Constraints**: existing outputs byte-identical (no existing function edited); no metric registry row, no CHART metric
(decision 325); offline; one rng call per statement

**Scale/Scope**: two headers, two sources, one test program, one CMake block

## Constitution Check

| Principle | Check | Result |
|-----------|-------|--------|
| I Native toolchains | plain C++20 | pass |
| II Offline deterministic core | pure functions; fixed seeds | pass |
| III Modular engines | additive functions; existing strategies untouched | pass |
| IV Verified MIDI correctness | every solver line rule-checked by an independent oracle | pass |
| V Proportionate verification | one ac test, three plants | pass |
| VI Honest quality | the report keeps training and evaluation data apart | pass |
| VII Provenance/licence | synthetic fixtures only; no corpora | pass |
| Qt-free core | generators module, mg_core only | pass |

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/2383-mg-2383-extends-mg-222-constrained-melody-search/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/oracle-and-distinctness.md
├── checklists/requirements.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/generators/melody_search.h   # boundedOracleSpace, oracleFeasible, oracleSatisfies (new)
src/generators/melody_search.cpp
include/midigenesis/generators/generators.h      # MarkovSetReport, markovSetDistinctness (new, beside MG-037 Markov)
src/generators/melody.cpp
tests/core_standalone/mg2383_search_oracle_check.cpp
tests/core/CMakeLists.txt                        # backlog.r8_110.ac01
```

**Structure Decision**: additive functions in the two existing modules; one standalone check program in the
mg_core_tests driver like MG-2287 and MG-2379.

## Complexity Tracking

None.
