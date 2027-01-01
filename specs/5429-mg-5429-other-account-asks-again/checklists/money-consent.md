# Money and Consent Checklist: Another account or key asks before it pays

**Purpose**: Check whether the requirements about who pays, the question and the stored checksum are complete, clear and testable
**Created**: 2026-12-31
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer finds the requirement well written. It says nothing about the code. The boxes belong to the reviewer.

## Completeness and clarity

- [ ] CHK001 Are all ways that send with the stored connection either listed or named as left out? [Completeness, Spec §FR-001, Assumptions]
- [ ] CHK002 Is it defined which values make two accounts the same? [Clarity, Spec §Clarifications, Key Entities]
- [ ] CHK003 Is it stated what counts as a Yes, what is preset, and how long a Yes counts? [Clarity, Spec §FR-002, Clarifications]
- [ ] CHK004 Is the moment of each comparison given relative to the other questions and the request? [Clarity, Spec §FR-002, §FR-004]
- [ ] CHK005 Is it stated what happens with a run when a request is refused in the middle of it? [Completeness, Spec §FR-004]

## Consistency and edge cases

- [ ] CHK006 Do the rules for an unreadable account agree between "counts as different" and "no question when nothing can pay"? [Consistency, Spec §FR-003, Edge Cases]
- [ ] CHK007 Does "no question with the same account" agree with older approvals that name none? [Consistency, Spec §FR-006, Clarifications]
- [ ] CHK008 Is the takeover by the key file's next account covered? [Coverage, Spec §Edge Cases]
- [ ] CHK009 Is it stated which AIs have no account to compare? [Coverage, Spec §Edge Cases]

## Privacy and measurability

- [ ] CHK010 Is it stated what may be shown, stored and logged about an account? [Completeness, Spec §FR-005]
- [ ] CHK011 Can each success criterion be counted in a test? [Measurability, Spec §SC-001 to SC-004]
