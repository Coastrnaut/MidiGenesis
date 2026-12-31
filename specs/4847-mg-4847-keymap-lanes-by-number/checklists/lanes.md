# Lanes Checklist: The kit's key map finds a lane by name, code or number, never by words

**Purpose**: Tests whether the requirements on finding a lane, on wrong maps and on the two checkers are complete, clear and consistent
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Ownership**: This checklist belongs to the reviewer. `[x]` means the reviewer found the requirement well written. It doesn't mean that work is done.

## Requirement Completeness

- [x] CHK001 Is the order of exact name, code and number stated for every case in which more than one of them fits? [Completeness, Spec §FR-001]
- [x] CHK002 Is it stated what the two commands answer when no entry is found? [Completeness, Spec §User Story 1]
- [x] CHK003 Are all places named where a lane is looked up, in the program and in the scripts? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK004 Is "lane number" defined so that "01", "1" and "11th voice" can be decided? [Clarity, Spec §Edge Cases]
- [x] CHK005 Is "mostly those of one dialect" defined, also for a tie and for a map without known names? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK006 Does the rule agree with FR-009 and FR-010 of MG-4576? [Consistency, Spec §Assumptions]
- [x] CHK007 Do FR-003 and FR-004 agree for the project's own industrial map? [Consistency, Spec §FR-004]

## Scenario and Edge Case Coverage

- [x] CHK008 Is the relative check, with a parent, covered as well as the absolute one? [Coverage, Spec §FR-003]
- [x] CHK009 Is a map of codes for the other dialect covered, or named as not recognised? [Coverage, Spec §Clarifications]
- [x] CHK010 Is a song that wasn't made from a chart covered? [Edge Case, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK011 Can each success criterion be decided by a number or a yes or no? [Measurability, Spec §SC-001 to SC-003]
- [x] CHK012 Is there a planted fault for each requirement that can fail without a visible error? [Acceptance Criteria, Spec §Acceptance points]

## Notes

- `/speckit-implement` reads the state of this list and doesn't change it.
