# Rejections Checklist: Restore works for every rejection

**Purpose**: Requirements quality for the sources, the order and the safety of rejections and restorations
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Note**: This checklist is reviewer-owned. `[x]` means that the reviewer finds the requirement well written; it does not mean that the work is done.

## Requirement Completeness

- [ ] CHK001 Are all places where a person can reject a proposal named? [Completeness, Spec §FR-001, §FR-002, §FR-003]
- [ ] CHK002 Is every reader that has to agree on the state named? [Completeness, Spec §FR-004]
- [ ] CHK003 Are the parts that a restore must leave unchanged listed one by one? [Completeness, Spec §FR-006]
- [ ] CHK004 Is it stated who may restore, and where? [Completeness, Spec §FR-006, Clarifications]

## Requirement Clarity

- [ ] CHK005 Is "the newest decision" defined for a rejection that has no time of its own? [Clarity, Spec §FR-005]
- [ ] CHK006 Is the "same proposal" defined by a list of properties that can be compared? [Clarity, Spec §SC-002]
- [ ] CHK007 Is it clear that sending back for revision isn't a rejection? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK008 Is the change to MG-4888's sentence on damaged records stated openly, and is it consistent with "no approval is weakened"? [Consistency, Spec §FR-009, §FR-010]
- [ ] CHK009 Do the assumption about the composer session's own row and the requirement that all readers agree fit together? [Consistency, Spec §FR-004, §Assumptions]
- [ ] CHK010 Is the boundary to MG-2901 stated? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK011 Can each success criterion be counted or compared? [Measurability, Spec §SC-001 to §SC-006]
- [ ] CHK012 Does each functional requirement have a scenario or a success criterion? [Traceability, Spec §FR-001 to §FR-010]

## Scenario and Edge Case Coverage

- [ ] CHK013 Are rejections of older programs covered, including those that can't be found any more? [Coverage, Spec §FR-003, Clarifications]
- [ ] CHK014 Are a rejection that can't be stored and a stop in the middle of a restore covered? [Coverage, Spec §FR-002, §FR-008]
- [ ] CHK015 Are a second restore, two programs at once, and music that was cleaned up covered? [Coverage, Spec §Edge Cases]
- [ ] CHK016 Is it required that nothing is sent, with a number that can be measured? [Coverage, Spec §FR-007, §SC-003]

## Notes

- `/speckit-implement` reads the state of the boxes and never changes it.
