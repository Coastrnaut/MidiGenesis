# Recovery Offer Requirements Checklist: Escape keeps the recovery journal

**Purpose**: Unit tests for the requirements of MG-1632 (destructive-action safety, keyboard and accessibility, journal
persistence, test oracles)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Destructive-action safety

- [x] CHK001 - Is every path that deletes the journal enumerated, and is a confirmed Discard the only one for a person? [Completeness, Spec §FR-004]
- [x] CHK002 - Are the default button and the Escape/close mapping of the confirmation question both specified as non-deleting? [Clarity, Spec §FR-003]
- [x] CHK003 - Is the behaviour defined when deletion after a confirmed discard fails? [Edge Case, Spec §Edge Cases]
- [x] CHK004 - Is it specified that a failed restore never deletes the journal? [Exception Flow, Spec §Edge Cases]
- [x] CHK005 - Is the exception for answers supplied from code bounded so it cannot be reached from a key press? [Consistency, Spec §FR-009]

## Keyboard and accessibility

- [x] CHK006 - Are keyboard mnemonics required for every button of both questions? [Coverage, Spec §FR-008]
- [x] CHK007 - Is the outcome announced in a place reachable without the dialog (status line), with distinct text per outcome? [Completeness, Spec §FR-005]
- [x] CHK008 - Is the meaning of Enter at the first question specified? [Gap]

## Journal persistence

- [x] CHK009 - Is "unchanged" defined measurably (byte-identical file) for the kept journal? [Measurability, Spec §SC-001]
- [x] CHK010 - Is it specified where the window autosaves after Keep for later, and that it never writes the kept file? [Completeness, Spec §FR-006]
- [x] CHK011 - Is the fate of the separate session journal on clean close and on crash specified? [Coverage, Spec §Edge Cases]
- [x] CHK012 - Is the shared-path rule of MG-345 (another window's journal) kept consistent with the new choices? [Consistency, Spec §Edge Cases]

## Workspace question

- [x] CHK013 - Is Escape at the workspace recovery question specified as non-writing, with an oracle? [Completeness, Spec §FR-007, §SC-003]

## Test oracles and traceability

- [x] CHK014 - Does each acceptance scenario map to a measurable success criterion? [Traceability, Spec §SC-001..004]
- [x] CHK015 - Is the ledger test name stated for the new check? [Traceability, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
