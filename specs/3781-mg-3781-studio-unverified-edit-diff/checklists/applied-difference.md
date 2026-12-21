# Applied Difference Requirements Checklist: MG-3781

**Purpose**: Unit tests for the requirements of the applied, unverified difference
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the content of the difference (section, bars, lanes, counts, clauses) fully listed? [Completeness, Spec §FR-002, FR-003]
- [ ] CHK002 - Is it stated which AI results get no difference? [Completeness, Spec §Edge Cases]
- [ ] CHK003 - Is the lifetime of the difference defined from start to end? [Completeness, Spec §FR-004, Clarifications]

## Requirement Clarity

- [ ] CHK004 - Is "unverified" defined by a checkable rule? [Clarity, Spec §Clarifications]
- [ ] CHK005 - Is the wording of the first line and the lane lines fixed? [Clarity, Spec §Clarifications, Contract]
- [ ] CHK006 - Is "changed since" defined for undo and for another edit? [Clarity, Spec §US1 scenario 2]

## Requirement Consistency

- [ ] CHK007 - Do scenario 3, FR-004 and Clarifications agree on when the difference goes away? [Consistency]
- [ ] CHK008 - Is the source of the counts the same as the accepted preview's? [Consistency, Spec §FR-002]

## Acceptance Criteria Quality

- [ ] CHK009 - Can the counts be verified independently of the panel? [Measurability, Spec §SC-001]
- [ ] CHK010 - Is there a criterion for the "changed since" wording? [Measurability, Spec §SC-003]

## Non-Functional and Assumptions

- [ ] CHK011 - Is it stated that showing the difference writes and sends nothing? [Non-functional, Spec §FR-005]
- [ ] CHK012 - Are accessibility needs stated (screen reader, keyboard)? [Accessibility, Spec §FR-006]
- [ ] CHK013 - Is the boundary to the Kept candidates list and to MG-3795 stated? [Scope, Spec §Assumptions, Input]

## Notes

- `/speckit-implement` reads this file; it does not change the markers.
