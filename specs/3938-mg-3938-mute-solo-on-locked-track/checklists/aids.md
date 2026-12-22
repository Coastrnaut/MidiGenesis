# Listening Aids Checklist: Mute, solo and group of a locked track stay available in a song folder

**Purpose**: Requirements quality of the exception and of its limits
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer found the requirement well written. It says nothing about the implementation.

## Requirement Completeness

- [ ] CHK001 Are the values that the exception covers listed completely? [Completeness, Spec §Key Entities]
- [ ] CHK002 Are the protected properties listed that a test has to cover? [Completeness, Spec §US2]
- [ ] CHK003 Are all writers named that stay strict? [Completeness, Spec §FR-004]
- [ ] CHK004 Are Undo, Redo and Restore each covered by a requirement? [Completeness, Spec §FR-002]

## Requirement Clarity

- [ ] CHK005 Is "the person's own edit" defined so that a writer can be told apart? [Clarity, Spec §Clarifications, §FR-004]
- [ ] CHK006 Is it clear what happens to a step that mutes and also changes something protected? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK007 Do classic song and folder have the same answer in every row? [Consistency, contract]
- [ ] CHK008 Is the exception consistent with the rule that lock changes change only locks? [Consistency, Spec §Clarifications]
- [ ] CHK009 Are the check before the edit and the check when storing required to agree? [Consistency, Spec §FR-005]

## Scenario and Edge Case Coverage

- [ ] CHK010 Is storing after the delay, and opening the folder again, addressed? [Coverage, Spec §US1]
- [ ] CHK011 Is "solo only this track" addressed, which changes several tracks? [Coverage, Spec §US1]
- [ ] CHK012 Are tracks of the same name addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 Is an edit addressed that is applied again over another writer's version? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK014 Does each acceptance point of the ledger have a success criterion or a requirement? [Traceability, Spec §SC-001 to §SC-004]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
