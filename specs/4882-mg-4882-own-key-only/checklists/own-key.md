# Whose Money Pays Checklist: A paid run uses only its own ring's keys

**Purpose**: Unit tests of the requirements for whose account a paid request charges
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the outside reader found the requirement well written. It says nothing about the code.

## Requirement Completeness

- [x] CHK001 Are requirements defined for every way a ring's key is chosen to pay: the one in use and the next one? [Completeness, Spec §US1, FR-001]
- [x] CHK002 Is it specified what stays unchanged after a refusal, item by item? [Completeness, Spec §FR-002]
- [x] CHK003 Are requirements defined for the time between the check and the send? [Coverage, Spec §FR-004]
- [x] CHK004 Are all commands that use a ring's key named, including those that cost nothing? [Completeness, Spec §FR-005, Assumptions]

## Requirement Clarity

- [x] CHK005 Is "another ring's key" defined by something the program can decide? [Clarity, Spec §FR-001, Key Entities]
- [x] CHK006 Does the spec say which two things the message names, and what the person does next? [Clarity, Spec §FR-003, Contract]
- [x] CHK007 Is it clear why a move to the next key is not allowed here? [Clarity, Spec §Clarifications, FR-002]

## Requirement Consistency

- [x] CHK008 Do the requirements agree with MG-4683 on what a check value can and can't show? [Consistency, Spec §FR-006]
- [x] CHK009 Is the reason shown in the gap between check and send consistent with FR-003, or is the difference stated? [Consistency, Spec §What this feature does not do]

## Acceptance Criteria Quality

- [x] CHK010 Can each success criterion be counted? [Measurability, Spec §SC-001..SC-004]
- [x] CHK011 Is SC-001 limited to entries with a check value, as FR-006 needs? [Consistency, Spec §SC-001]

## Edge Case Coverage

- [x] CHK012 Are entries without a check value, missing keys, unreadable keys and practice runs addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK013 Is the way back for the person defined when their own key is no longer stored under the name? [Recovery, Spec §FR-003]

## Security and Privacy

- [x] CHK014 Is it specified that no part of either key is shown, also by the free check? [Security, Spec §FR-003, SC-003]
- [x] CHK015 Does the spec say openly what remains unprotected? [Assumption, Spec §What this feature does not do]

## Notes

- `/speckit-implement` reads these boxes and never changes them.
- Ticked on 2026-12-28 from the outside reader's report MidiGenesis-tmp/closeout/converge-4962-g13.md, part (f), read at 59f7266c53. CHK013 stays open: the reader hesitated, because the text doesn't say that a new label starts with a fresh cap and no spend.
- The same report's section "Second reading", read at f9f01ec1e0, calls CHK013 met. The edge cases got that sentence afterwards, so CHK013 waits for another reading.
- CHK013 ticked on 2026-12-28 from the same report, section "Third reading", read at 2064f53f22.
