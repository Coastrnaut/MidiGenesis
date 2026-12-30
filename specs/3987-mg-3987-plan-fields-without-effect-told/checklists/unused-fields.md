# Fields, Measure and Sentence Checklist: Changes in the Plan editor that this song will not use are named

**Purpose**: Judge whether the requirements about the list of fields, the measure of a change and the sentence are complete and clear
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer finds the requirement well written. It does not mean that the work is done. The items are left open for the outside judge.

## Requirement Completeness

- [ ] CHK001 - Is every field and box of the Plan editor assigned to one of the two groups? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are layers and tuning, which have no field, dealt with explicitly? [Completeness, Spec §FR-001]
- [ ] CHK003 - Is the text of the sentence given word for word, with the names, order and separator of the fields? [Completeness, Spec §FR-005]
- [ ] CHK004 - Is it specified when there is no sentence? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK005 - Is "changed" defined by a measure that does not leave room for the raw proposal? [Clarity, Spec §FR-003]
- [ ] CHK006 - Is it clear how several changed boxes of Work to plan are named? [Clarity, Spec §FR-005, Clarifications]
- [ ] CHK007 - Is the place of the sentence relative to MG-3985's line unambiguous? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK008 - Do the acting fields agree with MG-3986 and MG-3988? [Consistency, Spec §FR-001, Assumptions]
- [ ] CHK009 - Do the rules for another, rejected, started or unreadable plan agree with MG-3985? [Consistency, Spec §FR-007, Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK010 - Can "every key of the stored form" be checked without a hand-written list going stale? [Measurability, Spec §FR-009]
- [ ] CHK011 - Are the numbers in the success criteria countable from the form? [Measurability, Spec §SC-001, §SC-002]

## Scenario Coverage

- [ ] CHK012 - Are the states after Save, after a restart and after opening from the list all covered? [Coverage, Spec §FR-004]
- [ ] CHK013 - Is it specified what happens to the measure when a new AI plan comes into review? [Coverage, Edge Cases]
- [ ] CHK014 - Is it stated that approval, storage and sends stay as they are? [Coverage, Spec §FR-008]

## Non-Functional Requirements

- [ ] CHK015 - Is the need of a screen reader specified? [Accessibility, Spec §FR-006]

## Dependencies & Assumptions

- [ ] CHK016 - Is the claim that no role request reads the fields without effect marked as a reading with its date? [Assumption]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
