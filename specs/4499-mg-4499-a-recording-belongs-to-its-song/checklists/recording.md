# Recording Checklist: A recording belongs to its song

**Purpose**: Check whether the requirements say completely and clearly what happens to a recording and to the arm when the song in the window changes
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that an independent reader found the requirement well written. It does not mean that the work is done. The writer ticks nothing.

## Requirement Completeness and Clarity

- [ ] CHK001 Are all ways named on which a person brings another song into the window? [Completeness, Spec §FR-001]
- [ ] CHK002 Is "another song" told apart from a branch, an edit or a saved copy of the same song? [Clarity, Spec §US2, §Assumptions]
- [ ] CHK003 Is the result of each answer specified for the recording, the present song and the song to open? [Completeness, Spec §US1, §FR-004]
- [ ] CHK004 Is it clear into which track the notes go in each case? [Clarity, Spec §FR-006, §Edge Cases]
- [ ] CHK005 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-010]

## Consistency

- [ ] CHK006 Is the border to MG-4461 (closing) the same in the fault text, the clarifications and the edge cases? [Consistency, Spec §Clarifications, §Edge Cases]
- [ ] CHK007 Do the ways without a question (Undo, a finished composition) agree with "never lost"? [Consistency, Spec §US3, §Clarifications]
- [ ] CHK008 Does the order of the questions agree with MG-4349? [Consistency, Spec §FR-001, §Assumptions]

## Scenario and Edge Case Coverage

- [ ] CHK009 Are requirements given for a recording that still runs when the song changes? [Coverage, Spec §FR-003, §FR-007]
- [ ] CHK010 Is the case covered in which Keep is refused? [Coverage, Spec §FR-004, §Edge Cases]
- [ ] CHK011 Is it specified what happens in a window that can't keep a composed song? [Coverage, Spec §Edge Cases]

## Measurability

- [ ] CHK012 Does each requirement have a criterion, a test on the person's way and one planted fault? [Acceptance Criteria, Spec §SC-001 to §SC-004]
