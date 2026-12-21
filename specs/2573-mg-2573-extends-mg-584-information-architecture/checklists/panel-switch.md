# Panel Switch Requirements Checklist: MG-2573

**Purpose**: Unit tests for the requirements of this feature
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are the kinds of switches listed completely, with exclusions? [Completeness, Spec §Clarifications, Assumptions]
- [ ] CHK002 - Is each of the four kinds of state covered by a requirement? [Completeness, Spec §FR-001 to FR-004]

## Requirement Clarity

- [ ] CHK003 - Is "playhead kept" defined while playing and while stopped? [Clarity, Spec §Clarifications, Edge Cases]
- [ ] CHK004 - Is "unsaved value" defined? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK005 - Do the requirements state that keeping a value does not apply it? [Consistency, Spec §FR-004, FR-005]

## Acceptance Criteria Quality

- [ ] CHK006 - Is the number and kind of switches in the criterion fixed? [Measurability, Spec §SC-001]
- [ ] CHK007 - Is the criterion free of machine timing? [Measurability, Spec §SC-001, Clarifications]

## Edge Case Coverage

- [ ] CHK008 - Is a value with keyboard focus addressed? [Coverage, Spec §Edge Cases]
