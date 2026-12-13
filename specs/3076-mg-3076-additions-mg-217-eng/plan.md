# Implementation Plan: Planted cases for the revision role's refusals

**Branch**: `feat/b1000-studio-edit-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Two functions of the revision role move unchanged into an internal header. Two new slots of `test_orch_revision` plant the
bad cases: three through `proposeRevisions`, the rest through the two functions.

## Technical Context

**Language/Version**: C++20; Qt Test for the test program
**Primary Dependencies**: `proposeRevisions` (MG-217), the engine `bass_root_fifth`
**Storage**: N/A
**Testing**: slots `rejectsPlantedVariants` and `outsideAndDistance`, also registered as
`backlog.mg_3076.ac01_planted_rejections` and `backlog.mg_3076.ac01_outside_and_distance`
**Target Platform**: Windows x64 of record; same code on Linux and macOS
**Project Type**: library test
**Performance Goals**: N/A
**Constraints**: no changed result, reason or seed
**Scale/Scope**: 1 internal header, 2 slots

## Constitution Check

*GATE: passed before research and again after design.*

- Qt-free core: the header has no Qt. Offline and deterministic: no provider, fixed seeds.
- Locks and approvals: not touched.

No violation to justify.

## Project Structure

```text
src/orchestration/specialists/revision_checks.h        jaccardDistance, outsideUnchanged
src/orchestration/specialists/revision_specialist.cpp  uses them
tests/unit/test_orch_revision.cpp                      two slots
tests/qt/CMakeLists.txt, tests/test-audit.tsv          two registrations
```

**Structure Decision**: the header stays in src/, because it is no public interface. `test_mcp_inspection` already includes such
a header.

## Complexity Tracking

None.
