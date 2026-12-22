# Recovery Requirements Quality Checklist: MG-1641

**Purpose**: Unit tests for the requirements of strict and salvage restore
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is "intact" (and therefore "damaged") defined in checkable terms? [Clarity, Clarifications]
- [ ] CHK002 - Is every field of the lost-version list specified? [Completeness, Spec §FR-005]
- [ ] CHK003 - Is the rule for a branch forked at a damaged version specified? [Completeness, Spec §FR-004]
- [ ] CHK004 - Are the parts salvage does not carry named? [Completeness, Spec §FR-005, Story 2 scenario 3]

## Consistency and Coverage

- [ ] CHK005 - Is strict restore kept the default with unchanged behaviour? [Consistency, Spec §FR-001, Story 1]
- [ ] CHK006 - Is "nothing hidden" stated as a countable rule? [Measurability, Spec §FR-005, SC-002]
- [ ] CHK007 - Are failure cases (nothing intact, unopenable, target exists) specified with nothing created? [Coverage, Spec §FR-006, Edge Cases]
- [ ] CHK008 - Are the song kinds and locks in kept versions addressed? [Coverage, Spec §Edge Cases]

## Acceptance and Replay

- [ ] CHK009 - Are SC-001..SC-004 countable on a planted damaged song? [Measurability, Spec §Success Criteria]
- [ ] CHK010 - Is it stated that the source is only read and its stored versions are not changed? [Coverage, Spec §FR-002, SC-004, Story 2 scenario 4]

## Notes

- Items are judged one by one; each ticked item names the section that meets it.
