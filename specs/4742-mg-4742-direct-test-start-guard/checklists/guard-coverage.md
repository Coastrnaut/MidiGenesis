# Guard Coverage Checklist: A test program started directly is guarded too

**Purpose**: Check that the requirements say completely and clearly when a test run is guarded
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: This custom checklist is reviewer-owned. `[x]` means the reviewer judged that the requirement text meets the
criterion; it does not mean the code is done. The builder leaves every box open for an outside judge.

## Requirement Completeness

- [x] CHK001 - Is every way of starting a test program (test tool, by hand, build-check step) covered by a requirement? [Completeness, Spec §FR-001, §FR-005]
- [x] CHK002 - Are test programs outside the three runners addressed, with what is and is not promised for them? [Completeness, Spec §FR-008]
- [x] CHK003 - Are the documented tools that contact a real model on purpose addressed? [Completeness, Spec §US2, §FR-007]

## Requirement Clarity

- [x] CHK004 - Is the result stated for every kind of value: absent, empty, on, off and not understood? [Clarity, Spec §FR-001..FR-003]
- [x] CHK005 - Is "before the chosen test program starts" clear about what may run earlier? [Clarity, Spec §FR-001]
- [x] CHK006 - Is the output that states the guard's state given exactly? [Clarity, Spec §FR-004]
- [x] CHK007 - Is it clear which operations of the second list are refused? [Clarity, Spec §FR-006, §Edge Cases]

## Requirement Consistency

- [x] CHK008 - Do the clarification on explicit values, FR-002 and FR-003 agree? [Consistency, Spec §Clarifications]
- [x] CHK009 - Is the different reading of unknown values by the runners and by the product explained? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK010 - Can each success criterion be decided by a count or a pass/fail result? [Measurability, Spec §SC-001..SC-005]
- [x] CHK011 - Is a planted fault required for each rule? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK012 - Is the behaviour of programs started by a test program specified? [Coverage, Spec §US1]
- [x] CHK013 - Is a test that switches the guard inside its own run addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Are differently written variable names addressed? [Edge Case, Spec §Edge Cases]

## Dependencies & Assumptions

- [x] CHK015 - Is the effect on already built copies stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
- Judged by the outside judge (a936c37bff2abf778), judge-files/4742.md: CHK002 to CHK015 met at a71737b63f, CHK001 met at
  the second look, 7212758e37. Ticked on 2026-12-25 on the lead's word.
