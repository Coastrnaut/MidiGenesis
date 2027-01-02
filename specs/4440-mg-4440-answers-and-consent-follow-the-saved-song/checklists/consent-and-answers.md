# Consent and Answers Checklist: Answers and consent follow a song from "New song with AI"

**Purpose**: Check that the requirements for the consent and the stored answers of a new song are complete, clear and testable
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer found the requirement well written. It says nothing about the code. The boxes stay open for an independent reader.

## Requirement Completeness

- [ ] CHK001 Are both routes (Claude Code, Claude API) named for the consent, and the difference between them for the stored answers? [Completeness, Spec §FR-002, §FR-010]
- [ ] CHK002 Is every way out of the new-song window covered: saved and opened, saved but not opened, save failed, closed without a song, window stays open? [Completeness, Spec §FR-004, §FR-005, Edge Cases]
- [ ] CHK003 Is it stated what happens to songs that were saved before this feature? [Completeness, Edge Cases]
- [ ] CHK004 Is each field of a row defined, with its text when it is missing? [Completeness, Spec §FR-007, §FR-008, Data model]

## Requirement Clarity

- [ ] CHK005 Is "the same song" defined without doubt, also for a second song from the same window? [Clarity, Spec §FR-001, §FR-004]
- [ ] CHK006 Are the conditions under which the consent is asked again listed one by one? [Clarity, Spec US1 scenario 3]
- [ ] CHK007 Is "stored answer" separated from a raw output and from a call that brought nothing? [Clarity, Words, Contract]

## Requirement Consistency

- [ ] CHK008 Do the requirements agree with the sentence of the consent that answers stay in the data folder and are not deleted with the song? [Consistency, Spec §FR-006, Assumptions]
- [ ] CHK009 Is it consistent that the consent's text says "this project" and that a consent counts for one song only? [Consistency, Spec §FR-003]
- [ ] CHK010 Do the file names in the contract agree with those of MG-4373? [Consistency, Research R4]

## Acceptance Criteria Quality

- [ ] CHK011 Can each planted fault turn only its own check red? [Measurability, Spec test table]
- [ ] CHK012 Can "asked once" be counted in a check, for each route? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [ ] CHK013 Is an outcome covered that is written during Apply, before and after the ID changes? [Coverage, Plan §5]
- [ ] CHK014 Are damaged, foreign and missing files covered, and a path that leads out of the folder? [Coverage, Spec §FR-008, Contract]
- [ ] CHK015 Is it acceptable that a failed save can leave an empty song with the same ID, and is that said? [Edge Case, Spec Edge Cases]

## Privacy and Accessibility

- [ ] CHK016 Is it stated that reading the list sends, changes and stores nothing? [Privacy, Spec §FR-009]
- [ ] CHK017 Are keyboard use and names for screen readers required for each part of the list? [Accessibility, Spec §FR-011]

## Dependencies & Assumptions

- [ ] CHK018 Are the neighbors in the same files named, with what each of them owns? [Dependency, Spec Assumptions, Plan Neighbours]
- [ ] CHK019 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-013, Assumptions]

## Notes

- `/speckit-implement` reads these boxes and doesn't change them.
