# Paid Stop Checklist: Ctrl+C ends a song factory run without losing a paid answer

**Purpose**: Requirements quality of the stop of paid command-line runs, for an outside judge
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer found the requirement well written. It says nothing about the code.

## Paid answers

- [x] CHK001 Is it defined what becomes of the answer under way after the first and after the second press? [Completeness, Spec §FR-001, §FR-005]
- [x] CHK002 Is the case of a whole answer that arrives at the moment of the end defined? [Edge Case, Spec §FR-005]
- [x] CHK003 Is it defined that the booking stays when a song is ended? [Completeness, Spec §FR-009]

## Truthful record and no resend

- [x] CHK004 Are "uncertain" and "nothing was sent" told apart by a rule that can be checked? [Clarity, Spec §FR-005]
- [x] CHK005 Is it defined which songs the same command sends after a stop? [Completeness, Spec §FR-007]
- [x] CHK006 Is the record defined when the system ends the program before it can finish the record? [Edge Case, Spec §Edge Cases]
- [x] CHK007 Do the requirements agree with the meaning of the STOP and PAUSE marks? [Consistency, Spec §FR-007, §Edge Cases]

## Texts

- [x] CHK008 Is every text at the start, at each press and at the end required, with its time and channel? [Completeness, Spec §FR-003, §FR-008, §FR-010]
- [x] CHK009 Is it clear for which runs the start text is required? [Clarity, Spec §FR-008]

## Waits and coverage

- [x] CHK010 Is the end of every wait bounded in seconds, and is the usage question that is finished first consistent with that bound? [Consistency, Spec §FR-006, §Edge Cases]
- [x] CHK011 Are interleaved runs, several songs at once and detached runs addressed? [Coverage, Spec §US1, §Edge Cases]
- [x] CHK012 Are the differences between Windows, Linux and macOS documented? [Coverage, Spec §Edge Cases]
- [x] CHK013 Is the statement on the three named loops backed by the places read, and is the condition for a later change defined? [Traceability, Spec §FR-011]

## Acceptance

- [x] CHK014 Can each success criterion be counted or timed? [Measurability, Spec §SC-001 to §SC-005]
