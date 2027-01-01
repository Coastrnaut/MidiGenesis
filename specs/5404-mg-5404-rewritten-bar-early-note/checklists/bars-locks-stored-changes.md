# Bars, Locks and Stored Changes Checklist: Writing a bar again keeps the early first note of the next bar

**Purpose**: judge the quality of the requirements on bar lines, locks and stored changes before the code is reviewed
**Created**: 2026-12-31
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer holds the requirement as well written. It does not mean that the work is done. The author ticks nothing.

## Requirement Completeness

- [x] CHK001 Are the owner bars of a note defined for every place of its start and end near a line? [Completeness, Spec §FR-001, contract table]
- [x] CHK002 Is every way in named, and every check behind it, with the ones that are left out and why? [Completeness, Spec §FR-003, §FR-015, Assumptions, research R1]
- [x] CHK003 Is the rule of a stored change defined for named, absent and unknown values? [Completeness, Spec §FR-007]
- [x] CHK004 Are requirements given for a new note that meets a kept one of the same pitch, at both edges? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK005 Is "early" given as a number of ticks, with the end of the note? [Clarity, Spec §FR-002]
- [x] CHK006 Is it clear which of two rules a request and a stored change use when no rule is named? [Clarity, Spec §FR-007, §FR-008]
- [x] CHK007 Is "bar line" separate from a selection edge between lines and from the end of the song? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK008 Do removing, writing and checking follow one definition? [Consistency, Spec §FR-002]
- [x] CHK009 Do the lock requirements agree with the rule when bar 1 is locked and bar 2 is written? [Consistency, Spec §FR-006, §US4]
- [x] CHK010 Is the reach the same as in MG-5403, with MG-4346 named for other reaches? [Consistency, Spec §FR-002, Edge Cases]

## Acceptance Criteria Quality

- [x] CHK011 Can "changes no note of any other bar" be measured in a named song? [Measurability, Spec §SC-002]
- [x] CHK012 Is the list of golden values complete enough to call every other change a fault? [Measurability, Spec §SC-005, research R6]

## Scenario and Edge Case Coverage

- [x] CHK013 Is a run that stops before the change and goes on after it covered, with the rule of each round? [Coverage, Spec §US5]
- [x] CHK014 Are a grace note, 21 ticks, a very long early note and the last bar covered? [Edge Case, Spec §US3, Edge Cases]
- [x] CHK015 Is the evolution covered, with stored runs? [Coverage, Spec §FR-011]

## Non-Functional Requirements and Assumptions

- [x] CHK016 Is it said that no request text and no tool of a role changes, and which patch help does? [Completeness, Spec §FR-010]
- [x] CHK017 Is the limit of a rule by distance written down as an assumption? [Assumption, Spec §Assumptions]
