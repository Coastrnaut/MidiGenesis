# Opening Checklist: Opening never creates a song

**Purpose**: Review whether the requirements for opening, refusing and creating are complete, clear and measurable
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Note**: This checklist is reviewer-owned. `[x]` means that the reviewer found the requirements-quality criterion satisfied; it does not mean that implementation work is complete.

## Requirement Completeness

- [x] CHK001 Is every way to a song listed as one that opens or one that creates? [Completeness, Spec §Every way to a song]
- [x] CHK002 Are the exact words and the code of each refusal given? [Completeness, Spec §FR-003, New wording]

## Requirement Clarity

- [x] CHK003 Is "a finished song" defined so that empty, half-made and foreign files can be told apart from it? [Clarity, Spec §US2, Key Entities]
- [x] CHK004 Is it clear what happens when the file can't be judged without writing? [Clarity, Clarifications, Edge Cases]

## Requirement Consistency

- [x] CHK005 Is the replaced rule of MG-4049 named, with its amendment and its test? [Consistency, Spec §What this replaces]
- [x] CHK006 Do "creates, changes and removes nothing" and the exception for the lock file agree? [Consistency, Spec §FR-002, Edge Cases]

## Acceptance Criteria Quality

- [x] CHK007 Can "leaves the folder as it was" and "opens with its notes" be measured? [Measurability, Spec §SC-001, §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK008 Are the way back (the file arrives later) and a song after a crash specified? [Coverage, Recovery, Spec §US1, §US2]
- [x] CHK009 Are unsaved changes in another song, a slow online file and a file that disappears meanwhile specified? [Coverage, Edge Cases]

## Notes

- Ticked by hand on 2026-12-29 from the outside reader's written report (a23c, closeout/reads-g18-group4.md: items read at da567d882a, the
  changed sentences at d1defdcee4).
- `/speckit-implement` reads checklist state but does not modify markers.
