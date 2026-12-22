# Section Filter Requirements Checklist: MG-1619

**Purpose**: Unit tests for the requirements on which changes touch a section
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text sound; it does not mean the work is done.

## Completeness

- [ ] CHK001 Is "sounds in the section" defined with both bounds (start before the end, end after the start)? [Clarity, Spec §FR-001]
- [ ] CHK002 Are tempo changes inside the section and tempo changes in force at its first beat both covered? [Completeness, Spec §FR-002]
- [ ] CHK003 Are key changes and the opening key both covered, with their range stated? [Completeness, Spec §FR-003]
- [ ] CHK004 Are removed tempo or key changes treated like added ones? [Coverage, Spec §Edge Cases]

## Consistency

- [ ] CHK005 Does the label filter follow the same rule as the `bar:<n>` filter? [Consistency, Spec §Edge Cases]
- [ ] CHK006 Is the promise that every earlier result is still found stated and measurable? [Measurability, Spec §FR-004, §SC-002]

## Edge Cases

- [ ] CHK007 Is a note ending exactly at the section start excluded? [Edge Case, Spec §Edge Cases]
- [ ] CHK008 Are controller changes and meter changes explicitly in or out of scope? [Scope, Spec §Clarifications, §Assumptions]

## Rules and Assumptions

- [ ] CHK009 Is "nothing stored" stated, so stored projects replay unchanged? [Assumption, Spec §FR-005]
- [ ] CHK010 Are the song kinds covered named, and the planted faults for SC-003 named? [Coverage, Spec §Assumptions, §SC-003]
