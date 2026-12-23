# Lost Work Requirements Checklist: An edit that could not be saved survives the end of the session

**Purpose**: Are the requirements on kept edits, the record of the close and the offer complete, clear and consistent?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: A box belongs to the reader who did not write the spec. `[x]` means that the requirement is well written, not that the code is done.

## Requirement Completeness

- [ ] CHK001 Is it said for each way a session can end (Windows' signal, crash, normal close, cancelled log-off) what happens to unsaved edits? [Completeness, Spec §FR-001, FR-002, Edge Cases]
- [ ] CHK002 Is every case listed in which a kept edit may be deleted, and are all others excluded? [Completeness, Spec §FR-010]
- [ ] CHK003 Is it said where the edit is kept when the song's folder can't be written, and what follows when no place can? [Completeness, Spec §FR-004, FR-005]
- [ ] CHK004 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-013]

## Requirement Clarity

- [ ] CHK005 Is "unsaved edits" defined, with its border to edits that wait for their first save? [Clarity, Spec §Background]
- [ ] CHK006 Is it unambiguous when a close counts as normal? [Clarity, Spec §FR-005, Clarifications]
- [ ] CHK007 Is the time until an edit is kept given as a number? [Clarity, Spec §FR-001, SC-003]
- [ ] CHK008 Is the effect of each of the four choices stated, with the default and the effect of Escape? [Clarity, Spec §FR-008]

## Requirement Consistency

- [ ] CHK009 Do the rule for the normal close and the story of the failed save say the same? [Consistency, Spec §US1, FR-005]
- [ ] CHK010 Do the borders to MG-4259, MG-4355 and MG-4356 leave no overlap and no gap? [Consistency, Spec §Assumptions]
- [ ] CHK011 Is the read-only case the same in the story, the edge cases and the requirements? [Consistency, Spec §US4, FR-011]

## Scenario and Edge Case Coverage

- [ ] CHK012 Is it stated what happens to a newer version of the song when edits are put back? [Coverage, Spec §FR-009]
- [ ] CHK013 Are a damaged kept edit, a kept edit of another song and several kept edits covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Is the end between "stored" and "kept edit removed" covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 Is it stated for every way of opening a song whether the offer comes? [Coverage, Spec §FR-006, US4]
- [ ] CHK016 Is it stated what a window that asks no questions does? [Coverage, Spec §FR-006]

## Acceptance Criteria Quality

- [ ] CHK017 Can each success criterion be counted, and does each ledger acceptance have at least one? [Measurability, Spec §SC-001 to SC-007]
- [ ] CHK018 Is each planted fault tied to one requirement? [Measurability, Spec §SC-007]

## Non-Functional Requirements

- [ ] CHK019 Is it stated what a kept edit must not hold, and that nothing is sent? [Privacy, Spec §FR-003, FR-012]
- [ ] CHK020 Are the known limits (the first half second, the first second after a refusal) stated as limits? [Assumption, Spec §Edge Cases]

## Notes

- `/speckit-implement` reads the state of these boxes and doesn't change it.
