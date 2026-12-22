# Determinism Checklist: The same plan gives the same song on every system

**Purpose**: Test the requirements for clarity, completeness and consistency
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer found the requirement well written, not that the code is done.

## Requirement Completeness

- [x] CHK001 Are all functions whose last digit may differ named, or is there a rule to tell them? [Completeness, Spec FR-001]
- [x] CHK002 Are the folders under the rule named? [Completeness, Spec FR-003]
- [x] CHK003 Is it required what the table contains beside the generators? [Completeness, Spec FR-004]
- [x] CHK004 Is the evidence for systems that are not on this computer required and named? [Completeness, Spec Assumptions]

## Requirement Clarity

- [x] CHK005 Are the accuracy bounds numbers, with the range of inputs they hold for? [Clarity, Spec FR-002]
- [x] CHK006 Is "every registered generator" defined for one that refuses the fixed input? [Ambiguity, Spec FR-004]
- [x] CHK007 Is it clear what happens to a changed row? [Clarity, Spec FR-005]

## Requirement Consistency

- [x] CHK008 Do "one table for all systems" and the existing tables per system agree? [Consistency, Spec Clarifications]
- [x] CHK009 Is the list of covered code the same in FR-001, FR-003 and the clarifications? [Consistency]

## Scenario and Edge Case Coverage

- [x] CHK010 Are overflow, underflow and undefined inputs described? [Edge Case]
- [x] CHK011 Is a new or removed generator covered? [Coverage, Spec US1]
- [x] CHK012 Is the limit about searches that compare measurements stated? [Coverage, Spec Edge Cases]

## Acceptance Criteria Quality

- [x] CHK013 Can "no change of old songs" be measured, with a baseline that was made before the change? [Measurability, Spec SC-003]

## Notes

- Review 2026-12-21. Failed first and corrected in the spec: CHK001 (FR-001 now gives the rule for the free functions), CHK006 (FR-004: a
  refusal is a row), CHK009 (the song text reader was in the plan only). The other ten held as written.
