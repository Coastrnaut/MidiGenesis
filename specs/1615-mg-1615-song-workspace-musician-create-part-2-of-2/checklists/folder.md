# Folder Name Requirements Checklist: MG-1615

**Purpose**: Unit tests for the requirements on folder-name limits, unchanged results and the kept display title
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text sound; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Are both limits (characters and bytes) stated with numbers? [Completeness, Spec §FR-001]
- [ ] CHK002 Are the forbidden characters and reserved names defined, or referenced to one rule? [Completeness, Spec §FR-002]
- [ ] CHK003 Is the numbered-folder case (" 2" .. " 99") covered by the limits? [Coverage, Spec §Edge Cases]
- [ ] CHK004 Is the reserved-name suffix case covered by the byte limit? [Edge Case, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK005 Is "every platform" named as specific platforms and their name limits? [Clarity, Spec §Clarifications]
- [ ] CHK006 Is "valid folder name" defined measurably (created and found)? [Measurability, Spec §SC-001]
- [ ] CHK007 Is "unchanged from today" bounded by an exact input class? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK008 Does the 128-byte cap agree with the quick start's title limit and the 256-byte song title limit? [Consistency, Spec §Assumptions]
- [ ] CHK009 Do FR-004 and story 1 scenario 3 describe the same display-title rule? [Consistency, Spec §FR-004]

## Scenario and Edge Coverage

- [ ] CHK010 Are combining marks and decomposed forms addressed? [Edge Case, Spec §Edge Cases, §Clarifications]
- [ ] CHK011 Is the all-forbidden-characters title addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 Is the set of test titles specified (scripts, emoji, marks, counts)? [Coverage, Spec §SC-001]

## Dependencies, Assumptions and Rules

- [ ] CHK013 Are stored songs and existing folders stated as untouched? [Assumption, Spec §FR-005]
- [ ] CHK014 Are offline, no-spend and no-metric-row rules stated? [Gap, Spec §Assumptions]
