# Export Requirements Checklist: Section clips by command and in the window

**Purpose**: Review whether the export requirements are complete, clear and consistent
**Created**: 2026-12-13
**Feature**: [spec.md](../spec.md)

**Ownership**: `[X]` means the reviewer found the requirement well written. It does not mean the work is done. Reviewed by the feature builder on 2026-12-13 before
`/speckit-analyze`, as the repository rule asks.

## Requirement Completeness

- [X] CHK001 Are all places that ask for clips named, and the ones that stay without? [Completeness, Spec §FR-001, §FR-008, §Assumptions]
- [X] CHK002 Is it defined what a section without a name, without bars or without music gives? [Edge Case, Spec §Edge Cases]
- [X] CHK003 Is it defined what a person without a mouse needs for the box? [Coverage, Gap]

## Requirement Clarity

- [X] CHK004 Is the counting of bars in a range defined? [Clarity, Spec §FR-001]
- [X] CHK005 Is it defined which of two sections keeps its name when numbers are given? [Clarity, Spec §FR-003, §Edge Cases]
- [X] CHK006 Is it defined how an item is read that could be a name and a range? [Ambiguity, Spec §FR-001]

## Requirement Consistency

- [X] CHK007 Do the refusals agree between export, preview and dry run? [Consistency, Spec §FR-004, §FR-006]
- [X] CHK008 Does "unchanged without the option" agree with the new result line? [Consistency, Spec §FR-007, §FR-011]

## Scenario Coverage

- [X] CHK009 Is it defined what happens when the song changes while the guided export is open? [Coverage, Gap]
- [X] CHK010 Are files of an earlier export addressed? [Coverage, Spec §US2]

## Acceptance Criteria Quality

- [X] CHK011 Can each success criterion be counted or compared? [Measurability, Spec §SC-001 to §SC-004]

## Notes

- CHK003, CHK005, CHK006 and CHK009 were not met by the first text. The spec was extended (FR-008 and three edge cases); the others were met as written.
- `/speckit-implement` reads the state of this list and does not change it.
