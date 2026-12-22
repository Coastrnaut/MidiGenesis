# Promotion Safety Checklist: MG-2481 preview and lineage

**Purpose**: Requirements-quality review of the promotion preview and note lineage
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Are all five preview states named with the condition for each? [Completeness, Spec §FR-003, US1]
- [x] CHK002 - Are the identities of both the candidate and the version it is compared with required? [Completeness, Spec §FR-001, FR-002]
- [x] CHK003 - Are before and after values required for every note in the delta? [Completeness, Spec §FR-004]
- [x] CHK004 - Are the three lineage origins and removed notes all specified? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 - Is the order in which states are decided specified, so exactly one applies? [Clarity, Spec §FR-003]
- [x] CHK006 - Is "later edit" defined by which versions are searched? [Clarity, Spec §Clarifications, FR-006]
- [x] CHK007 - Is the scope of the delta (notes only, other changes counted) stated? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 - Is the stale state consistent with the delta being marked not current? [Consistency, Spec §US1, FR-004]
- [x] CHK009 - Is the "base" of a candidate the same version MG-388's promote decision records? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK010 - Does each acceptance test name a planted fault that must make it fail? [Measurability, Spec §SC-003]
- [x] CHK011 - Are the fixture counts (5 states, 4 note changes) exact? [Measurability, Spec §SC-001]

## Non-Functional Requirements

- [x] CHK012 - Is it stated that the preview never promotes and promotion stays the person's explicit act? [Non-Functional, Spec §FR-005]
- [x] CHK013 - Is it stated that neither read stores anything? [Non-Functional, Spec §SC-004, NFR-001]
- [x] CHK014 - Are edge cases (unknown version, no parent, not an alternative, read-only, doubly changed note) covered? [Coverage, Spec §Edge Cases]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
