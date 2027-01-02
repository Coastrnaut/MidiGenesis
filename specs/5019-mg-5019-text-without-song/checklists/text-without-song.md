# Text without a song Checklist: A text typed without a song isn't lost at the close

**Purpose**: Requirements quality for what is kept, where, what is asked and what is said
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Ownership**: A reviewer ticks an item when the requirement is written well enough. `[x]` doesn't mean that anything is implemented.

## Requirement Completeness

- [ ] CHK001 Are both kinds of text named, and is it defined what counts as typed? [Completeness, Spec §FR-001, §FR-006]
- [ ] CHK002 Is the folder specified, with the reason for the choice? [Completeness, Spec §Clarifications, Assumptions]
- [ ] CHK003 Is every message specified with its wording? [Completeness, contracts/messages.md]

## Requirement Clarity

- [ ] CHK004 Is "without a song" defined for a window that shows an old project file? [Clarity, Spec §Clarifications]
- [ ] CHK005 Is it clear which answer loses the text and which one is preset? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK006 Do the rules for an access key at a close and at a sign-out agree with each other? [Consistency, Spec §FR-004, §User Story 3]
- [ ] CHK007 Do the requirements agree with those of MG-4942 for a song, where they describe the same behaviour? [Consistency, Spec §User Scenarios]

## Acceptance Criteria Quality

- [ ] CHK008 Can "0 are lost without the person's own choice" be measured from the scenarios? [Measurability, Spec §SC-001]
- [ ] CHK009 Is the one allowed difference between the kept and the typed text named? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK010 Are requirements defined for a folder that takes no file? [Coverage, Spec §User Story 2]
- [ ] CHK011 Is it specified how a person learns of a text that was kept when nobody was there? [Coverage, Spec §FR-007]
- [ ] CHK012 Are two windows, a repeated close and a removed file addressed? [Edge Case, Spec §Edge Cases, §FR-005]
- [ ] CHK013 Is the text in the "New song" window named as out of scope, with the reason? [Coverage, Spec §Assumptions]

## Non-Functional Requirements

- [ ] CHK014 Is it specified that the text stays on this computer? [Privacy, Spec §FR-008]

## Notes

- `/speckit-implement` reads the state of this list and doesn't change it.
