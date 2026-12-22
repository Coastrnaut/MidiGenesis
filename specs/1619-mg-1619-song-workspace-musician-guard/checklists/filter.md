# Section Filter Requirements Checklist: MG-1619

**Purpose**: Unit tests for the requirements on which changes touch a section
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text sound; it does not mean the work is done.

## Completeness

- [x] CHK001 Is "sounds in the section" defined with both bounds (start before the end, end after the start)? [Clarity, Spec §FR-001] (met: FR-001 states start before the section's end and end after its start)
- [x] CHK002 Are tempo changes inside the section and tempo changes in force at its first beat both covered? [Completeness, Spec §FR-002] (met: FR-002 names both inside the section and in force at the first beat; Edge Cases repeat the in-force case)
- [x] CHK003 Are key changes and the opening key both covered, with their range stated? [Completeness, Spec §FR-003] (met: FR-003, fixed in review to name the range: sections that start before the first key change, or all)
- [x] CHK004 Are removed tempo or key changes treated like added ones? [Coverage, Spec §Edge Cases] (met: Edge Cases: a removed tempo or key change counts like one added; FR-002/003 say added, removed or changed)

## Consistency

- [x] CHK005 Does the label filter follow the same rule as the `bar:<n>` filter? [Consistency, Spec §Edge Cases] (met: Edge Cases: bar:<n> follows the same rule)
- [x] CHK006 Is the promise that every earlier result is still found stated and measurable? [Measurability, Spec §FR-004, §SC-002] (met: FR-004 and SC-002 (earlier results unchanged or only gain sounding versions))

## Edge Cases

- [x] CHK007 Is a note ending exactly at the section start excluded? [Edge Case, Spec §Edge Cases] (met: Edge Cases: a note ending at the chorus start is not counted)
- [x] CHK008 Are controller changes and meter changes explicitly in or out of scope? [Scope, Spec §Clarifications, §Assumptions] (met: Clarifications (controllers out) and Assumptions (meters out))

## Rules and Assumptions

- [x] CHK009 Is "nothing stored" stated, so stored projects replay unchanged? [Assumption, Spec §FR-005] (met: FR-005 nothing stored; replay unchanged)
- [x] CHK010 Are the song kinds covered named, and the planted faults for SC-003 named? [Coverage, Spec §Assumptions, §SC-003] (met: Assumptions name workspace songs and exclude classic .mgproj; SC-003 names three planted faults)
