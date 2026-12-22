# Saving Checklist: A paid reply that could not be saved is never a finished song

**Purpose**: check that the requirements on lost texts, the stop of the run, resends and unchanged calls are complete and clear
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the requirement is well written, not that it is built.

## Lost texts

- [ ] CHK001 Is it named for every text file of an attempt whether a failed save matters? [Completeness, Spec §FR-001]
- [ ] CHK002 Is it stated where a lost text is kept, and in which form for the stream? [Clarity, Spec §FR-002]
- [ ] CHK003 Is it stated that facts never come from a file that could not be stored? [Completeness, Spec §FR-004]
- [ ] CHK004 Is the state defined for a lost text of a cell that already failed, was refused or timed out? [Coverage, Spec §FR-001]

## The stop of the run

- [ ] CHK005 Is it clear which sends may still finish, and which must not start? [Clarity, Spec §FR-003]
- [ ] CHK006 Is it defined which stop reason wins when a usage limit and a failed save come together? [Consistency, Spec §FR-003]
- [ ] CHK007 Is the case defined in which nothing at all can be written? [Coverage, Spec §FR-005]

## No resend

- [ ] CHK008 Is the one command named that makes a new attempt? [Clarity, Spec §FR-006]

## Unchanged calls

- [ ] CHK009 Can "as before" be checked for the files, the records and the request? [Measurability, Spec §FR-010]
- [ ] CHK010 Is "while it arrives" given as a time? [Measurability, Spec §FR-008]
- [ ] CHK011 Is it stated what a failure in the middle of the stream does to the paid call? [Coverage, Spec §FR-008]
- [ ] CHK012 Is it excluded that the lost text gets into a log or on the screen? [Privacy, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the marks and does not change them.
