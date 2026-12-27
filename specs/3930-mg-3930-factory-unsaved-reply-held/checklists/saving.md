# Saving Checklist: A paid reply that could not be saved is never a finished song

**Purpose**: check that the requirements on lost texts, the stop of the run, resends and unchanged calls are complete and clear
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the requirement is well written, not that it is built.

## Lost texts

- [x] CHK001 Is it named for every text file of an attempt whether a failed save matters? [Completeness, Spec §FR-001] — FR-001 names all four kinds of file, the own file of each reply among them; the edge case says the same (judged again 2026-12-22 after the edge case was corrected)
- [x] CHK002 Is it stated where a lost text is kept, and in which form for the stream? [Clarity, Spec §FR-002] — FR-002: in the record, by file name; for the stream the text of each reply
- [x] CHK003 Is it stated that facts never come from a file that could not be stored? [Completeness, Spec §FR-004] — FR-004
- [x] CHK004 Is the state defined for a lost text of a cell that already failed, was refused or timed out? [Coverage, Spec §FR-001] — FR-001 second sentence and the clarification: state and code stay

## The stop of the run

- [x] CHK005 Is it clear which sends may still finish, and which must not start? [Clarity, Spec §FR-003] — FR-003: those under way finish, no next one starts
- [x] CHK006 Is it defined which stop reason wins when a usage limit and a failed save come together? [Consistency, Spec §FR-003] — FR-003: a stop that ends every arm keeps its code; a pause and a model limit do not (judged again 2026-12-22 after FR-003 changed)
- [x] CHK007 Is the case defined in which nothing at all can be written? [Coverage, Spec §FR-005] — FR-005 and Story 2

## No resend

- [x] CHK008 Is the one command named that makes a new attempt? [Clarity, Spec §FR-006] — FR-006: factory rerun

## Unchanged calls

- [x] CHK009 Can "as before" be checked for the files, the records and the request? [Measurability, Spec §FR-010] — FR-010 lists files, fields, events lines, request, arguments and environment; SC-004 checks with the earlier tests
- [x] CHK010 Is "while it arrives" given as a time? [Measurability, Spec §FR-008] — FR-008 and SC-005: one second
- [x] CHK011 Is it stated what a failure in the middle of the stream does to the paid call? [Coverage, Spec §FR-008] — FR-008: the call goes on and the file is tried once more
- [x] CHK012 Is it excluded that the lost text gets into a log or on the screen? [Privacy, Spec §Assumptions] — second assumption: only in the record, never in events.log or on the screen

## Notes

- `/speckit-implement` reads the marks and does not change them.
- Judged item by item against spec.md and the contract on 2026-12-22; CHK001 and CHK006 needed a change of the spec.
