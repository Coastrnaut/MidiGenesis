# Lock Follow-up Requirements Checklist (MG-2438)

**Purpose**: Unit tests for the requirements of the MG-325 follow-up
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about implementation.

## Follow

- [ ] CHK001 - Is "follow the writer" defined as a checkable read result, distinct from the GUI's refresh? [Clarity, Spec §FR-001, Clarifications]
- [ ] CHK002 - Is the read-only refusal stated with its code while following? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the mid-read case given an outcome? [Edge Case, Spec §Edge Cases]

## Lock ownership

- [ ] CHK004 - Is it stated that ownership rests on the operating-system lock only, for both a stale "released" and an unreadable description? [Clarity, Spec §FR-003, US2]
- [ ] CHK005 - Is the diagnosis wording constrained (names the process, says in use, never free or released)? [Measurability, Spec §FR-004]
- [ ] CHK006 - Is it stated where a product change goes if the current diagnosis or read path does not meet the requirement? [Assumption, Spec §Assumptions]

## Planted copies and scope

- [ ] CHK007 - Is each planted copy defined for its acceptance item and kept out of the product? [Measurability, Spec §FR-005, Clarifications]
- [ ] CHK008 - Is the GUI boundary (AC-2) stated as a split with its contents? [Scope, Spec §FR-006, US3]
- [ ] CHK009 - Do the success criteria name one test per requirement, using the ledger's test prefix? [Traceability, Spec §SC-001..004]
- [ ] CHK010 - Is it stated that the lock file format and stored projects do not change? [Completeness, Spec §Edge Cases]
