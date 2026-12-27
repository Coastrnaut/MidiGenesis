# Folder Name Requirements Checklist: MG-1615

**Purpose**: Unit tests for the requirements on folder-name limits, unchanged results and the kept display title
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text sound; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are both limits (characters and bytes) stated with numbers? [Completeness, Spec §FR-001]
- [x] CHK002 Are the forbidden characters and reserved names defined, or referenced to one rule? [Completeness, Spec §FR-002]
- [x] CHK003 Is the numbered-folder case (" 2" .. " 99") covered by the limits? [Coverage, Spec §Edge Cases]
- [x] CHK004 Is the reserved-name suffix case covered by the byte limit? [Edge Case, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK005 Is "every platform" named as specific platforms and their name limits? [Clarity, Spec §Clarifications]
- [x] CHK006 Is "valid folder name" defined measurably (created and found)? [Measurability, Spec §SC-001]
- [x] CHK007 Is "unchanged from today" bounded by an exact input class? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK008 Does the 128-byte cap agree with the quick start's title limit and the 256-byte song title limit? [Consistency, Spec §Assumptions]
- [x] CHK009 Do FR-004 and story 1 scenario 3 describe the same display-title rule? [Consistency, Spec §FR-004]

## Scenario and Edge Coverage

- [x] CHK010 Are combining marks and decomposed forms addressed? [Edge Case, Spec §Edge Cases, §Clarifications]
- [x] CHK011 Is the all-forbidden-characters title addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Is the set of test titles specified (scripts, emoji, marks, counts)? [Coverage, Spec §SC-001]

## Dependencies, Assumptions and Rules

- [x] CHK013 Are stored songs and existing folders stated as untouched? [Assumption, Spec §FR-005]
- [x] CHK014 Are offline, no-spend and no-metric-row rules stated? [Gap, Spec §Assumptions]

## Notes

- Review 2026-12-22: 14/14 ticked. Fixes: CHK003 numbered folder bound (131 bytes) stated; CHK004 suffix result bounded at 128
  bytes; CHK012 the six test titles named.
