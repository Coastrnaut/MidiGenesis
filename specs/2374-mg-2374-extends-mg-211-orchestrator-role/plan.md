# Implementation Plan: Orchestrator voiced-pair texture and ranking check (MG-2374)

**Branch**: `feat/r7-g135-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Add an optional texture style to the MG-211 orchestrator request. `voiced_pair` filters dry-run candidates by a voiced-pair
judge, refuses one-voice instruments and widens the attempt budget; the empty style leaves the passed code path untouched.
A Qt-free check asserts the voiced-pair outcome and the candidate ranking (separation, centrality, score, order).

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (orchestrator, CompositionState, MGL parser/compiler, generator registry)
**Storage**: none
**Testing**: `mg_core_tests` program `orchestrator_texture_check`, CTest `orchestration.orchestrator_texture`; the MG-211 Qt
unit tests (`test_orch_orchestrator`) keep passing
**Target Platform**: Windows x64, Linux, macOS
**Project Type**: library change in mg_core
**Performance Goals**: at most 2 x strategies dry runs per voiced-pair request (bounded)
**Constraints**: no Qt, no network, no provider; empty style byte-identical output
**Scale/Scope**: two edited files, one new check program

## Constitution Check

- Qt-free core: PASS. Offline: PASS. Locks and transactional changes: unchanged (candidates still dry-run on a copy).
- Preserve fixtures: PASS (empty style is the old route; no golden changes).

## Project Structure

```text
include/midigenesis/orchestration/orchestrator.h   (OrcRequest.texture, kVoicedPairTexture, isVoicedPair)
src/orchestration/orchestrator.cpp                 (validation, filter, attempt budget, rationale)
tests/core_standalone/orchestrator_texture_check.cpp (new)
tests/core/CMakeLists.txt, tests/governance/gate_core_step/core-step-dropped-tests.tsv
```

## Complexity Tracking

None.
