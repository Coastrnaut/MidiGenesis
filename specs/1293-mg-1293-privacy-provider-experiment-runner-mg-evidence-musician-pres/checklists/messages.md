# Length-stop message requirements checklist: MG-1293

**Purpose**: Unit tests for the requirements of the cut-off message (typed reason, known/unknown breakdown, no asserted
cause, privacy)
**Created**: 2026-12-18

`[x]` means the reviewer judged the requirement text satisfactory; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the typed reason (code, kind, stop reason) fixed for every breakdown case? [Completeness, Spec §FR-001, SC-003]
- [x] CHK002 - Are all three usage cases (breakdown, no breakdown, no usage) given a message? [Completeness, contracts/length-stop.md, Edge Cases]
- [x] CHK003 - Is the known-zero case distinguished from unknown? [Completeness, Spec US1 scenario 4]

## Requirement Clarity

- [x] CHK004 - Is "asserting a cause" defined by concrete banned wording? [Clarity, Clarifications]
- [x] CHK005 - Is the wording of the known case specified with both numbers? [Clarity, Spec §FR-003, contract]

## Requirement Consistency

- [x] CHK006 - Do the advice text and the failure message agree (neither asserts a cause when unknown)? [Consistency, Spec §FR-004, §FR-005]
- [x] CHK007 - Is the truncated-with-text case unchanged consistently with MG-178? [Consistency, Edge Cases, Clarifications]

## Acceptance Criteria Quality

- [x] CHK008 - Is the planted unknown-breakdown stop stated with its pass condition? [Acceptance, Spec §SC-004]
- [x] CHK009 - Can each success criterion be checked from the message and code alone? [Measurability, SC-001..SC-004]

## Non-Functional: Privacy

- [x] CHK010 - Is it required that messages hold counts only (no prompt, reply or credential text)? [Privacy, Spec §FR-006]
- [x] CHK011 - Is it stated that no stored record schema changes? [Scope, Clarifications]

## Dependencies and Assumptions

- [x] CHK012 - Is the assumption about which providers report a breakdown documented? [Assumption, Spec §Assumptions, Clarifications]
- [x] CHK013 - Are the carried rows excluded explicitly? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
