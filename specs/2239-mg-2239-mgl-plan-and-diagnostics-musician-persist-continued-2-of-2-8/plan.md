# Implementation Plan: Minimal conflict set for an impossible melody request (MG-2239, AC-1)

**Branch**: `feat/g-findings-2` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

Add to the Qt-free generators an exact feasibility check for a constrained-melody request (reachability over positions x candidate pitches, the same filters as the beam search, no pruning) and QuickXplain over the four musician constraints. The MCP `melody.constrained` tool (no anchors), on `search.infeasible`, appends the minimal conflict set to the refusal text. `constrainedMelody` and every success path are unchanged.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core generators (`src/generators/melody.cpp`, `include/midigenesis/generators/generators.h`); MCP tool `src/mcp/tools/melody_tools.cpp`
**Testing**: standalone check `tests/core_standalone/melody_conflict_check.cpp` in mg_core_tests, CTest `backlog.cap_0598.ac01_minimal_conflict_set` (row in tests/governance/gate_core_step/core-step-dropped-tests.tsv); regressions `test_generators`, `test_melody_search`, the MCP melody suites
**Constraints**: Qt-free; deterministic; no change to successful outputs or other refusals

## Constitution Check

- Qt-free core: new code in mg_core generators, no Qt. PASS
- Preserve fixtures: generator and success paths untouched; only one refusal text grows. PASS
- No neural models, offline: pure search. PASS
- Research provenance: QuickXplain (Junker, "QUICKXPLAIN: Preferred Explanations and Relaxations for Over-Constrained Problems", AAAI 2004) cited in research.md. PASS

## Project Structure

```text
include/midigenesis/generators/generators.h   # melodyFeasible, minimalMelodyConflict
src/generators/melody.cpp                     # both, after constrainedMelody
src/mcp/tools/melody_tools.cpp                # refusal text on search.infeasible (no anchors)
tests/core_standalone/melody_conflict_check.cpp
tests/generators/CMakeLists.txt               # registration
```
