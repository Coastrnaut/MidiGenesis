# Requirements Quality Checklist: slice f disposition (MG-1083f)

**Purpose**: Unit tests for the requirements of the slice-f disposition record
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 - Is the counting rule for an assertion site stated for both test styles (unittest asserts and FAIL exits)? [Clarity, Spec §FR-001, §Edge Cases]
- [ ] CHK002 - Is each retained-Python subject named with its census class so the route rule is decidable? [Completeness, Spec §FR-002, §Assumptions]
- [ ] CHK003 - Is the rule for finding tmpclean.py importers stated? [Clarity, Spec §Clarifications]
- [ ] CHK004 - Is the route of the residual tied to the retirement of the module it observes? [Consistency, Spec §Clarifications, §FR-002]

## Acceptance Criteria Quality

- [ ] CHK005 - Are the success criteria countable and linked to named tests? [Measurability, Spec §SC-001..004]
- [ ] CHK006 - Does each user story have Given/When/Then scenarios? [Acceptance Criteria, Spec §US1..US2]

## Constraints

- [ ] CHK007 - Are the prohibited edits (registration, deviation, frozen, gated specs, pinned paper files, citations.py) stated? [Completeness, Spec §FR-005]
- [ ] CHK008 - Is the effect on census and map rows of kept files stated without contradiction? [Consistency, Spec §FR-004]

## Notes

- Reviewed before /speckit-analyze.
