# View Refusal Requirements Checklist: MG-1620

**Purpose**: Unit tests for the requirements on the view limits, the message, the kept view and the saved song
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 Are both view limits (saved text size and hidden-track count) stated with numbers? [Completeness, Spec §FR-001]
- [ ] CHK002 Is the message content defined (names the view, says the song is not affected)? [Completeness, Spec §FR-001]
- [ ] CHK003 Are the song kinds covered named, with the path each takes? [Completeness, Assumption]

## Requirement Clarity

- [ ] CHK004 Is "the song is still saved" defined as a countable outcome? [Clarity, Spec §SC-002]
- [ ] CHK005 Is the limit boundary (inclusive or exclusive) stated? [Clarity, Edge Case]

## Requirement Consistency

- [ ] CHK006 Do FR-004 and the Clarifications agree on when the message is shown (once per oversized view)? [Consistency, Spec §FR-004]
- [ ] CHK007 Is refusing whole (no trimming) consistent across the spec and the plan? [Consistency]

## Scenario and Edge Coverage

- [ ] CHK008 Is the read-only song case defined? [Coverage, Edge Case]
- [ ] CHK009 Is the earlier view's fate after a refusal defined? [Coverage, Spec §FR-002]

## Dependencies and Constraints

- [ ] CHK010 Are the GUI part as a studio window split, offline, no spend and no metric rows stated? [Assumption]

## Notes

- `/speckit-implement` reads this state; it never changes the markers.
