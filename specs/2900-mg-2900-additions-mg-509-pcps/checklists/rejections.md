# Rejections Checklist: Restore works for every rejection

**Purpose**: Requirements quality for the sources, the order and the safety of rejections and restorations
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Note**: This checklist is reviewer-owned. `[x]` means that the reviewer finds the requirement well written; it does not mean that the work is done.

**"g34d" beside a tick**: independent reader, yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 1 (kept as reads-g34d-block1.md, sha256 e95547ca30), read at cd0451833d. Ticked by hand from that report on 2026-12-30.

## Requirement Completeness

- [x] CHK001 (g34d) Are all places where a person can reject a proposal named? [Completeness, Spec §FR-001, §FR-002, §FR-003]
- [x] CHK002 (g34d) Is every reader that has to agree on the state named? [Completeness, Spec §FR-004]
- [x] CHK003 (g34d) Are the parts that a restore must leave unchanged listed one by one? [Completeness, Spec §FR-006]
- [x] CHK004 (g34d) Is it stated who may restore, and where? [Completeness, Spec §FR-006, Clarifications]

## Requirement Clarity

- [x] CHK005 (g34d) Is "the newest decision" defined for a rejection that has no time of its own? [Clarity, Spec §FR-005]
- [x] CHK006 (g34d) Is the "same proposal" defined by a list of properties that can be compared? [Clarity, Spec §SC-002]
- [x] CHK007 (g34d) Is it clear that sending back for revision isn't a rejection? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK008 (g34d) Is the change to MG-4888's sentence on damaged records stated openly, and is it consistent with "no approval is weakened"? [Consistency, Spec §FR-009, §FR-010]
- [x] CHK009 (g34d) Do the assumption about the composer session's own row and the requirement that all readers agree fit together? [Consistency, Spec §FR-004, §Assumptions]
- [x] CHK010 (g34d) Is the boundary to MG-2901 stated? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK011 (g34d) Can each success criterion be counted or compared? [Measurability, Spec §SC-001 to §SC-006]
- [x] CHK012 (g34d) Does each functional requirement have a scenario or a success criterion? [Traceability, Spec §FR-001 to §FR-010]

## Scenario and Edge Case Coverage

- [x] CHK013 (g34d) Are rejections of older programs covered, including those that can't be found any more? [Coverage, Spec §FR-003, Clarifications]
- [x] CHK014 (g34d) Are a rejection that can't be stored and a stop in the middle of a restore covered? [Coverage, Spec §FR-002, §FR-008]
- [x] CHK015 (g34d) Are a second restore, two programs at once, and music that was cleaned up covered? [Coverage, Spec §Edge Cases]
- [x] CHK016 (g34d) Is it required that nothing is sent, with a number that can be measured? [Coverage, Spec §FR-007, §SC-003]

## Notes

- `/speckit-implement` reads the state of the boxes and never changes it.
