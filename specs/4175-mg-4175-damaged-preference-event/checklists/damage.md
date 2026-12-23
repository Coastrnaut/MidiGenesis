# Damaged Entry Checklist: One damaged preference entry does not block a task's preferences for good (MG-4175)

**Purpose**: Unit tests for the requirements on damaged preference entries, reset and the person's view
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means a reviewer who did not write the spec judged the item met. Boxes are left open for that reader.

## Requirement Completeness

- [ ] CHK001 - Is every kind of damaged entry listed (not readable data, not a record, another format label, unknown choice value)? [Completeness, Spec §Edge Cases]
- [ ] CHK002 - Is it stated which readers get the readable choices and which of them name the damaged entries? [Completeness, Spec §FR-002, §Clarifications]
- [ ] CHK003 - Are the reset outcomes defined for every window state (readable only, readable and damaged, damaged only, empty)? [Completeness, Spec §US2, §FR-004]
- [ ] CHK004 - Is the effect of section choices on damaged entries stated? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK005 - Is "named" defined (number and record ids, and where they appear)? [Clarity, Spec §FR-002, §FR-003]
- [ ] CHK006 - Is "the window" (after the task's latest reset) defined consistently wherever damaged entries are counted? [Clarity, Spec §FR-001, §FR-006]

## Requirement Consistency

- [ ] CHK007 - Do FR-005 (reset record gains the damaged count only above 0) and SC-005 (tasks without damage unchanged) agree? [Consistency]
- [ ] CHK008 - Is MG-504's earlier rule that a damaged choice is reported, not hidden, kept by the new naming? [Consistency, Spec §FR-002, Assumption]

## Acceptance Criteria Quality

- [ ] CHK009 - Is a planted fault named for AC-1 with the observation that fails? [Acceptance Criteria, Spec §SC-004]
- [ ] CHK010 - Can "nothing is deleted" be measured by a count of stored entries? [Measurability, Spec §SC-003]

## Scenario Coverage

- [ ] CHK011 - Is the person's way (the preference panel) the primary scenario for every user story? [Coverage, Spec §US1-3]
- [ ] CHK012 - Is the case of a damaged entry of another task covered? [Coverage, Spec §US1 scenario 3]

## Exception Flow

- [ ] CHK013 - Is a failure to read the store kept as a failure, distinct from a damaged entry? [Exception Flow, Spec §FR-008]

## Dependencies & Assumptions

- [ ] CHK014 - Is it stated that repairing damaged entries and the bounded scan window are out of scope? [Assumption, Spec §Assumptions]

## Notes

- Judged by a reader who did not write the spec, before the id is recorded.
