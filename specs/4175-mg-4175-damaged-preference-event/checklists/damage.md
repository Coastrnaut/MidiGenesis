# Damaged Entry Checklist: One damaged preference entry does not block a task's preferences for good (MG-4175)

**Purpose**: Unit tests for the requirements on damaged preference entries, reset and the person's view
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means a reviewer who did not write the spec judged the item met. Boxes are left open for that reader.

## Requirement Completeness

- [x] CHK001 - Is every kind of damaged entry listed (not readable data, not a record, another format label, unknown choice value)? [Completeness, Spec §Edge Cases] (right in the second reading of rechecks/round3-boxes-l.md, 2026-12-23: Edge Cases 1 lists the four kinds and says what happens to a known choice without both takes, as the scan in preference_feedback.cpp does; first reading wrong: that choice was not named)
- [x] CHK002 - Is it stated which readers get the readable choices and which of them name the damaged entries? [Completeness, Spec §FR-002, §Clarifications] (right, rechecks/round3-boxes-l.md: FR-002, Clarifications 1)
- [x] CHK003 - Are the reset outcomes defined for every window state (readable only, readable and damaged, damaged only, empty)? [Completeness, Spec §US2, §FR-004] (right, rechecks/round3-boxes-l.md: US2-AC1 both, AC2 damaged only, AC4 empty; readable only FR-004 and SC-005)
- [x] CHK004 - Is the effect of section choices on damaged entries stated? [Completeness, Spec §Edge Cases] (right, rechecks/round3-boxes-l.md: Edge Cases 4)

## Requirement Clarity

- [x] CHK005 - Is "named" defined (number and record ids, and where they appear)? [Clarity, Spec §FR-002, §FR-003] (right in the second reading of rechecks/round3-boxes-l.md, 2026-12-23: Edge Cases 1 "by its record id", FR-002 and FR-003 number and ids; the panel line shows exactly these, preference_feedback_panel.cpp:197; first reading wrong: Edge Cases 1 promised a reason that the panel does not show)
- [x] CHK006 - Is "the window" (after the task's latest reset) defined consistently wherever damaged entries are counted? [Clarity, Spec §FR-001, §FR-006] (right, rechecks/round3-boxes-l.md: "after the task's latest reset" in FR-001, FR-004, FR-006)

## Requirement Consistency

- [x] CHK007 - Do FR-005 (reset record gains the damaged count only above 0) and SC-005 (tasks without damage unchanged) agree? [Consistency] (right, rechecks/round3-boxes-l.md: FR-005 and SC-005)
- [x] CHK008 - Is MG-504's earlier rule that a damaged choice is reported, not hidden, kept by the new naming? [Consistency, Spec §FR-002, Assumption] (right, rechecks/round3-boxes-l.md: Assumptions 2, FR-002)

## Acceptance Criteria Quality

- [x] CHK009 - Is a planted fault named for AC-1 with the observation that fails? [Acceptance Criteria, Spec §SC-004] (right, rechecks/round3-boxes-l.md: SC-004, with what is seen)
- [x] CHK010 - Can "nothing is deleted" be measured by a count of stored entries? [Measurability, Spec §SC-003] (right, rechecks/round3-boxes-l.md: SC-003, US3-AC1)

## Scenario Coverage

- [x] CHK011 - Is the person's way (the preference panel) the primary scenario for every user story? [Coverage, Spec §US1-3] (right, rechecks/round3-boxes-l.md: US1 and US2 in the panel; US3-AC1 the panel lists it and the person resets)
- [x] CHK012 - Is the case of a damaged entry of another task covered? [Coverage, Spec §US1 scenario 3] (right, rechecks/round3-boxes-l.md: US1-AC3)

## Exception Flow

- [x] CHK013 - Is a failure to read the store kept as a failure, distinct from a damaged entry? [Exception Flow, Spec §FR-008] (right, rechecks/round3-boxes-l.md: FR-008, Edge Cases 2)

## Dependencies & Assumptions

- [x] CHK014 - Is it stated that repairing damaged entries and the bounded scan window are out of scope? [Assumption, Spec §Assumptions] (right, rechecks/round3-boxes-l.md: Assumptions 1 and 5)

## Notes

- Judged by a reader who did not write the spec, before the id is recorded.
