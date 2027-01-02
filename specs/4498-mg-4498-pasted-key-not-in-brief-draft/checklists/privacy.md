# Privacy Checklist: A pasted API key is never stored in a brief draft

**Purpose**: Judge whether the written requirements keep a credential out of the song in every case they name
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer who didn't write the spec finds the requirement well written. It doesn't mean that the code works.

## Requirement Completeness

- [ ] CHK001 Are all text fields of the brief named to which the rule applies? [Completeness, Spec §FR-001, User Story 1]
- [ ] CHK002 Is it stated what stays stored when a new draft is held back? [Completeness, Spec §FR-002]
- [ ] CHK003 Are the other ways to store a brief named, with the reason why they need no change? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [ ] CHK004 Is "key-like text" defined precisely enough to decide any given text? [Clarity, Spec §Words]
- [ ] CHK005 Is it clear what the person reads and when the message goes? [Clarity, Spec §FR-003, §FR-005]

## Edge Case Coverage

- [ ] CHK006 Are a key typed letter by letter, an oversized text and an old draft with a key each addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK007 Is the loss of unsaved changes, when the song is closed in this state, stated and acceptable? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK008 Can SC-001 be counted, with one case for each field? [Measurability, Spec §SC-001]

## Dependencies & Assumptions

- [ ] CHK009 Is it said which keys are not recognised? [Assumption, Spec §Edge Cases]
- [ ] CHK010 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-006, Plan §Public pages]

## User Story 2: the New song window

- [ ] CHK011 Is every way out of the window named at which nothing with a key may be written? [Completeness, Spec §FR-007]
- [ ] CHK012 Is it stated what stays in the settings when a draft is held back, and what the person reads? [Clarity, Spec §FR-007]
- [ ] CHK013 Is it clear what happens to the words of a draft from an earlier version when it is removed? [Clarity, Spec §FR-008]
- [ ] CHK014 Are the draft that can't be read and the settings that can't be written both addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 Do the rules for the title, the lyrics and the other texts agree with each other? [Consistency, Spec §FR-009, §FR-010, §Assumptions]
- [ ] CHK016 Is it said which text of the window is not covered, with the reason? [Coverage, Spec §Edge Cases]
- [ ] CHK017 Can SC-001 and SC-003 be decided by reading one named settings value? [Measurability, Spec §SC-001, §SC-003]
- [ ] CHK018 Is it stated what the person reads when the settings can't be written, and what the window may not claim? [Clarity, Spec §FR-011]
- [ ] CHK019 Do the refusals of title, lyrics and genre each have a scenario or an edge case, and a measurable outcome? [Coverage, Spec §FR-009, §FR-010, §SC-004]
- [ ] CHK020 Is it said which sentences belong to the feature and which wait for the owner? [Consistency, Spec §FR-006, §FR-012]
