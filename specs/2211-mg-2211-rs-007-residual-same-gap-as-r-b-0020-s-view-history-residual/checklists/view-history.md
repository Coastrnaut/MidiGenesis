# View History Requirements Checklist: MG-2211

**Purpose**: Unit tests for the requirements of this feature
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are all parts of a view listed (track, bars, pitch area, zoom)? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is it stated what the history leaves alone? [Completeness, Spec §FR-005, Assumptions]
- [ ] CHK003 - Is the start and end of the history's life defined? [Completeness, Spec §FR-007, Key Entities]

## Requirement Clarity

- [ ] CHK004 - Is the moment a view counts quantified? [Clarity, Spec §Clarifications]
- [ ] CHK005 - Are the status texts at both ends fixed? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK006 - Is the use of Alt+Left and Alt+Right consistent with existing keys in the roll? [Consistency, Spec §Clarifications, Research R3]

## Acceptance Criteria Quality

- [ ] CHK007 - Can "same view" be measured exactly? [Measurability, Spec §SC-001]
- [ ] CHK008 - Is "song unchanged" measurable? [Measurability, Spec §SC-003]

## Edge Case Coverage

- [ ] CHK009 - Are playback scrolling, deleted tracks and the size limit addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK010 - Is a menu route besides the keys required? [Coverage, Spec §FR-002]
