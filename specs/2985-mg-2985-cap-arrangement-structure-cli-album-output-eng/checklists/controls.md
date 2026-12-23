# Controls Requirements Quality Checklist: MG-2985

**Purpose**: Validate the requirements of bible field to track controls
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-quality criterion met, not that work is built.
`/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [x] CHK001 - Are "controls" listed field by field? [Completeness, Spec §intro, FR-001]
- [x] CHK002 - Is "targets" defined by a rule that gives the targeted tracks for any key count? [Completeness, Spec §intro, FR-002]

## Requirement Clarity

- [x] CHK003 - Is "equal" defined for targeted and non-targeted rows? [Clarity, Clarifications Q3]
- [x] CHK004 - Is the key text form in the output stated? [Clarity, Clarifications Q5]
- [x] CHK005 - Is the reason the tempo band stays fixed stated? [Clarity, Spec §Assumptions, Clarifications Q1]

## Requirement Consistency

- [x] CHK006 - Do the slots stated in US1 agree with the slot rule for 5 and for 2 tracks? [Consistency, Spec §US1, contract]

## Acceptance Criteria Quality

- [x] CHK007 - Are the success criteria countable (2 of 5 rows change, 2 of 2 planted lists rejected)? [Measurability, Spec §SC-001, SC-002]
- [x] CHK008 - Is each planted list's expected rejection stated? [Acceptance Criteria, Spec §US2]

## Scenario and Edge Case Coverage

- [x] CHK009 - Are one key and more keys than tracks covered? [Edge Case, Spec §Edge Cases, FR-005]

## Non-Functional and Dependencies

- [x] CHK010 - Are offline, 0 USD and no product change stated? [Non-Functional, Spec §FR-006]
- [x] CHK011 - Are the fresh-project and fixture-song dependencies stated? [Dependency, Clarifications Q2]
