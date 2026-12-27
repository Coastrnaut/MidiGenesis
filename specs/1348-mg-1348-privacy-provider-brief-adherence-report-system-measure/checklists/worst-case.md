# Worst-case Requirements Quality Checklist: MG-1348

**Purpose**: Unit tests for the role-limit worst case and the upper-bound line
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Arithmetic

- [x] CHK001 - Is the number of calls defined, including the final turn without tools? [Clarity, Spec §FR-001, §Clarifications]
- [x] CHK002 - Are the example numbers in the stories consistent with that count? [Consistency, Spec §US1]
- [x] CHK003 - Is the source of each worst-case number (max turns, maximum output, per-call estimate, prices) named? [Completeness, Spec §FR-001, §FR-004]

## Bound versus estimate

- [x] CHK004 - Is the exact upper-bound sentence given, separating the bound from the estimate? [Clarity, Spec §FR-002, §Clarifications]
- [x] CHK005 - Is the line required in every answer form (JSON and text, with or without session and prices)? [Coverage, Spec §FR-002, §US2]

## Session coverage

- [x] CHK006 - Is `covered` defined for each case (covered, not covered with dimension, no session)? [Completeness, Spec §FR-003, §Edge Cases]
- [x] CHK007 - Is it stated that `covered` never changes the per-call admission? [Consistency, Spec §FR-003]

## Tests and constraints

- [x] CHK008 - Is the planted fault stated and tied to the named test? [Traceability, Spec §FR-006]
- [x] CHK009 - Are offline, mock-only, consent and registry constraints stated? [Constraint, Spec §FR-005]
- [x] CHK010 - Is the dependency on MG-1319 stated? [Dependency, Spec §Depends on]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
