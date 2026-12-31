# Lost Work Checklist: Save points by stage keep the drafts

**Purpose**: Are the requirements complete and clear enough that no typed or paid work can disappear, or come back under a wrong name?
**Created**: 2026-12-31
**Feature**: [spec.md](../spec.md)

**Ownership**: a box is ticked by an independent reader, for the wording of the requirements, not for the code.

## Completeness

- [ ] CHK001 Is every writer of a run's record named, and is said what each one keeps? [Completeness, Spec §FR-001, §FR-002, §FR-003]
- [ ] CHK002 Is the resume record of a paid run named as part of the text? [Completeness, Spec §FR-002]
- [ ] CHK003 Is said on which branch a text stays and when it is shown there, also while another branch is in front? [Coverage, Spec §FR-004]
- [ ] CHK004 Is the base (MG-4387) named, with what this page adds to it and what it doesn't repeat? [Dependency, Spec §Base]

## Clarity

- [ ] CHK005 Is "typed text" defined so that an emptied text and a start mark without text can't be confused? [Clarity, Spec §Clarifications, §FR-008]
- [ ] CHK006 Is "applied" defined by something that can be measured, with its first and last version? [Measurability, Spec §FR-006, §Clarifications]
- [ ] CHK007 Is said which time is shown, so that old text never looks like today's? [Clarity, Spec §FR-009]

## Consistency

- [ ] CHK008 Do FR-006 and FR-007 agree for a text that was applied and typed anew later? [Consistency]
- [ ] CHK009 Do FR-008 and MG-4387 FR-012 agree on what hides an older text? [Consistency, Spec §SC-004]
- [ ] CHK010 Does each requirement have a test and a fault that turns it red? [Acceptance Criteria, Spec §Which test]

## Edge cases and limits

- [ ] CHK011 Is said what happens with a text that can't be read, for the record, its bytes and for a new text? [Edge Case, Spec §FR-005, §Edge Cases]
- [ ] CHK012 Is said what a read-only song does? [Edge Case, Spec §FR-009, §Edge Cases]
- [ ] CHK013 Are all five known limits named, each with what the person sees and why nothing is guessed there? [Assumption, Spec §Assumptions]
- [ ] CHK014 Is the bound of the search given in numbers, with what happens beyond it? [Clarity, Spec §FR-011]
- [ ] CHK015 Is excluded that this feature sends anything or starts a run? [Coverage, Spec §FR-010]

## Notes

- The implement step reads these boxes and doesn't change them.
