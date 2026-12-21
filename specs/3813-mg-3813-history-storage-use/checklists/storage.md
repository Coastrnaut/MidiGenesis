# Storage Use Requirements Quality Checklist: MG-3813

**Purpose**: Unit tests for the requirements on the ranked storage list, disk sizes and permanent-removal wording
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is every kind of stored content covered, including kinds the program does not know? [Completeness, Spec §FR-001, Edge Cases]
- [x] CHK002 Is the number of named versions, and which versions qualify, stated? [Completeness, Spec §FR-002]
- [x] CHK003 Is it stated what counts as the song file and what counts as a backup? [Completeness, Spec §FR-003, Assumptions]

## Requirement Clarity and Consistency

- [x] CHK004 Is the base of the percent share defined, and its rounding? [Clarity, Spec §FR-001, Clarifications]
- [x] CHK005 Is the order defined for equal sizes? [Clarity, Edge Cases]
- [x] CHK006 Is "says that it is permanent" given as concrete words? [Clarity, Clarifications, contracts/storage-use.md]
- [x] CHK007 Do the contract's texts and FR-003..FR-005 agree? [Consistency, contracts/storage-use.md]
- [x] CHK008 Is the window's name (with "cleanup") reconciled with "no implied undoable cleanup"? [Consistency, Clarifications]

## Scenario and Edge Case Coverage

- [x] CHK009 Are a new song, a read-only song and unreadable backups covered? [Coverage, Edge Cases]
- [x] CHK010 Is the behaviour after a removal followed by Undo specified? [Coverage, Spec §US2]

## Acceptance Criteria and Non-Functional

- [x] CHK011 Can every success criterion be counted or timed? [Measurability, Spec §SC-001..004]
- [x] CHK012 Are keyboard reach and accessible names required? [Accessibility, Spec §FR-007]
- [x] CHK013 Is it stated that showing the use changes nothing? [Safety, Spec §FR-006]

## Notes

- Reviewed 2026-12-21 by the feature agent before analyze: 13/13 met. CHK004 needed the rounding in FR-001; CHK009 needed
  the unreadable-folder text in the contract (both fixed).
