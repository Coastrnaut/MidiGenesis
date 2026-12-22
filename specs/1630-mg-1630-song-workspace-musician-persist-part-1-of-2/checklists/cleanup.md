# Failed Compose Requirements Checklist: MG-1630

**Purpose**: Unit tests for the requirements on a failed compose leaving no files
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 Are all three kinds of non-song folder named? [Completeness, Spec §User Story 1]
- [ ] CHK002 Is "no files behind" defined precisely? [Completeness, Spec §FR-002, Clarifications]

## Requirement Clarity

- [ ] CHK003 Is it clear for which folders "a later create works" holds? [Clarity, Spec §FR-003, Edge Cases]
- [ ] CHK004 Is the refusal message content stated? [Clarity, Spec §FR-002]

## Requirement Consistency

- [ ] CHK005 Does the On main paragraph agree with "no product change" in the Assumptions? [Consistency]
- [ ] CHK006 Is the scope of compose routes consistent between Clarifications and Scenarios? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK007 Are the success criteria countable? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK008 Is the AC's own failure (a database left behind) named in a requirement? [Acceptance, Spec §FR-004]

## Dependencies and Constraints

- [ ] CHK009 Is it stated what happens if the new check fails on main? [Assumption]
- [ ] CHK010 Are song kinds, offline and no spend stated? [Assumption]

## Notes

- `/speckit-implement` reads this state; it never changes the markers.
