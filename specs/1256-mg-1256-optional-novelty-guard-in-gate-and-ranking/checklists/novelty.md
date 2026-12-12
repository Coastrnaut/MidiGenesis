# Novelty Guard Requirements Quality Checklist: Optional novelty guard in gate and ranking

**Purpose**: Unit tests for the requirements of MG-1256 (selection order, reporting, CLI surface, safety)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Is the novelty measure named as a registered metric with its meaning? [Completeness, Spec §User Story 1, §FR-007]
- [x] CHK002 - Is the exact position of novelty in the selection order specified relative to every existing tie-break? [Completeness, Spec §FR-002]
- [x] CHK003 - Are all new result fields of the CLI listed with their types and when they appear? [Completeness, Spec §FR-005, §User Story 2]
- [x] CHK004 - Is the new selection reason named? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK005 - Is "novelty decided its place" defined precisely enough to compute from the archive? [Clarity, Spec §FR-004]
- [x] CHK006 - Is "equal objective" defined by the components it compares? [Clarity, Spec §FR-002]
- [x] CHK007 - Is how two novelty values compare (exact, no tolerance) stated? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 - Are default-off behaviour statements consistent between FR-001, FR-006, US2 scenario 2 and SC-003? [Consistency]
- [x] CHK009 - Is "band deviation" in the input reconciled with the loop's Chebyshev deviation? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK010 - Does every acceptance scenario name its CTest test? [Measurability, Spec §User Stories]
- [x] CHK011 - Is the planted failure for the behaviour check stated (guard-off band-centred selection)? [Measurability, Spec §User Story 1]
- [x] CHK012 - Is the planted pool described (equal checks, one novel candidate) so the AC pass condition is reproducible? [Measurability, Spec §User Story 1]

## Edge Case and Exception Coverage

- [x] CHK013 - Is unknown novelty handled for ties (unknown vs known, two unknowns)? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is it stated that novelty never outranks hard checks, guard violations or Chebyshev deviation? [Edge Case, Spec §Edge Cases, §Clarifications]
- [x] CHK015 - Is the invalid flag value case defined with exit code and error code, and "nothing written"? [Exception Flow, Spec §User Story 2]
- [x] CHK016 - Is the behaviour for arms without the archive selector defined? [Coverage, Spec §Edge Cases]

## Non-Functional, Safety and Dependencies

- [x] CHK017 - Are offline/mock-only and no-provider-contact constraints stated? [Non-Functional, Spec §Assumptions]
- [x] CHK018 - Is it stated that novelty is a measurement, not musical quality? [Compliance, Spec §FR-007]
- [x] CHK019 - Is the decision-log impact (schema unchanged, reason visible) stated? [Dependency, Spec §Clarifications]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
