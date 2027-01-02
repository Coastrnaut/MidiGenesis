# Privacy Wording Checklist: The Transcripts window names the AI text that is kept unencrypted

**Purpose**: Judge whether the requirements lead to a text that a person can rely on when they delete private text
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer who didn't write the spec finds the requirement well written. It doesn't mean that the code works.

## Requirement Completeness

- [ ] CHK001 Are all kinds of readable AI text named, each with its place? [Completeness, Spec §FR-002]
- [ ] CHK002 Is it stated that the buttons do not reach these texts? [Completeness, Spec §FR-003]
- [ ] CHK003 Is the person's own text, which the window leaves out, named as left out? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [ ] CHK004 Is the false sentence quoted, so that its removal can be decided? [Clarity, Spec §FR-001]
- [ ] CHK005 Would a person without knowledge of the program understand where each text stands? [Clarity, Spec §FR-002]

## Requirement Consistency

- [ ] CHK006 Do the requirements agree with the privacy guide? [Consistency, Spec §SC-002]
- [ ] CHK007 Are the statements that must stay listed one by one? [Consistency, Spec §FR-004]

## Edge Case Coverage

- [ ] CHK008 Is it stated what holds when encryption isn't available? [Coverage, Spec §Edge Cases]

## Dependencies & Assumptions

- [ ] CHK009 Which public page names this behaviour, and does it change with this feature? [Completeness, Plan §Public pages]
