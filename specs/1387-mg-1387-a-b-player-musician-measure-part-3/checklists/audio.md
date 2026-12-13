# Audio Requirements Checklist: Hear two versions at the same loudness

**Purpose**: Review whether the loudness requirements can be measured and leave no gap
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[X]` means the reviewer found the requirement well written. It does not mean the work is done. Reviewed by the feature
builder on 2026-12-12 before `/speckit-analyze`, as the repository rule asks.

## Requirement Completeness

- [X] CHK001 Is the measurement method named by its standard? [Completeness, Spec §FR-002]
- [X] CHK002 Are the values that must be shown listed? [Completeness, Spec §FR-004]
- [X] CHK003 Is the result with matching off defined? [Completeness, Spec §FR-005]

## Requirement Clarity

- [X] CHK004 Is the side that gets the gain defined? [Clarity, Spec §FR-002, §Clarifications]
- [X] CHK005 Is it defined on which samples loudness is measured? [Clarity, Spec §Clarifications]
- [X] CHK006 Is the tolerance a number with a unit? [Measurability, Spec §SC-001]

## Scenario Coverage

- [X] CHK007 Are silent and very short sides covered with and without matching? [Edge Case, Spec §FR-006]
- [X] CHK008 Is a missed target covered? [Exception Flow, Spec §FR-003]
- [X] CHK009 Is the result after a failed write defined? [Recovery, Spec §FR-008]
- [X] CHK010 Is material named on which an average-level match would be wrong? [Coverage, Spec §SC-003]

## Dependencies & Assumptions

- [X] CHK011 Is the boundary to the studio panel stated? [Assumption, Spec §Assumptions]

## Notes

- All items were met by the spec as written after `/speckit-clarify`; no spec change was needed.
