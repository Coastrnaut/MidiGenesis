# Privacy Requirements Quality Checklist: Import an archive with a locked transcript

**Purpose**: Unit tests for the requirements of MG-1308 (sealed transcript, plain-text leakage, music independence, plant)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Sealed Transcript

- [x] CHK001 - Is "unchanged after a refused attempt" defined with the exact facts compared? [Clarity, Spec §Clarifications, FR-003]
- [x] CHK002 - Is the number of wrong attempts stated? [Measurability, Spec §US1-2, SC-002]
- [x] CHK003 - Is the expected refusal code named? [Clarity, Spec §FR-003]
- [x] CHK004 - Is recovery with the right secret after refusals required? [Coverage, Spec §FR-005]

## Plain-text Leakage

- [x] CHK005 - Are all places searched for plain text listed (archive, imported files, messages)? [Completeness, Spec §FR-004, Clarifications]
- [x] CHK006 - Is byte-for-byte carriage of the protected transcript required? [Clarity, Spec §FR-002]

## Music Independence

- [x] CHK007 - Is "music plays" defined measurably? [Clarity, Spec §Assumptions, SC-001]
- [x] CHK008 - Is it required that music plays before and after refused attempts? [Coverage, Spec §Edge Cases, SC-001]

## Plant and Assumptions

- [x] CHK009 - Is the plant defined precisely enough to show the check can fail? [Measurability, Spec §US1-4, Clarifications]
- [x] CHK010 - Is the meaning of "passphrase" reconciled with the product's account-bound protection? [Assumption, Spec §Assumptions]
- [x] CHK011 - Is the default (unprotected) archive behaviour stated as out of scope or unchanged? [Scope, Spec §Edge Cases]

## Notes

- Reviewed by the feature agent right after generation (lead brief): 11/11 met, no spec change needed.
