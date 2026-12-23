# Listening Aids Checklist: Mute, solo and group of a locked track stay available in a song folder

**Purpose**: Requirements quality of the exception and of its limits
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer found the requirement well written. It says nothing about the implementation.

## Requirement Completeness

- [x] CHK001 Are the values that the exception covers listed completely? [Completeness, Spec §Key Entities]
  - Three: mute, solo, group.
- [x] CHK002 Are the protected properties listed that a test has to cover? [Completeness, Spec §US2]
  - Scenario 2.1 names seven.
- [x] CHK003 Are all writers named that stay strict? [Completeness, Spec §FR-004]
  - FR-004 names six; every other writer is strict because it declares nothing.
- [x] CHK004 Are Undo, Redo and Restore each covered by a requirement? [Completeness, Spec §FR-002]
  - FR-002 names the three.

## Requirement Clarity

- [x] CHK005 Is "the person's own edit" defined so that a writer can be told apart? [Clarity, Spec §Clarifications, §FR-004]
  - First clarification and FR-004: the studio's edit path declares it, no other writer does.
- [x] CHK006 Is it clear what happens to a step that mutes and also changes something protected? [Clarity, Spec §FR-003]
  - FR-003: the whole step is refused.

## Requirement Consistency

- [x] CHK007 Do classic song and folder have the same answer in every row? [Consistency, contract]
  - The contract has a column for each. Merges, agents and tools exist only for folders; the classic column says refused because no path accepts them.
- [x] CHK008 Is the exception consistent with the rule that lock changes change only locks? [Consistency, Spec §Clarifications]
  - Second clarification: such a step is accepted; the locked music may still not change.
- [x] CHK009 Are the check before the edit and the check when storing required to agree? [Consistency, Spec §FR-005]
  - FR-005 with the reason.

## Scenario and Edge Case Coverage

- [x] CHK010 Is storing after the delay, and opening the folder again, addressed? [Coverage, Spec §US1]
  - Scenario 1.1 and SC-001 (half a second).
- [x] CHK011 Is "solo only this track" addressed, which changes several tracks? [Coverage, Spec §US1]
  - Scenario 1.4.
- [x] CHK012 Are tracks of the same name addressed? [Edge Case, Spec §Edge Cases]
  - Second edge case.
- [x] CHK013 Is an edit addressed that is applied again over another writer's version? [Edge Case, Spec §Edge Cases]
  - Last edge case: strict, as merges are.

## Acceptance Criteria Quality

- [x] CHK014 Does each acceptance point of the ledger have a success criterion or a requirement? [Traceability, Spec §SC-001 to §SC-004]
  - AC-1 = SC-001 and 1.3, AC-2 = SC-002, AC-3 = SC-003, AC-4 = FR-006; the planted faults = SC-004.

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
