# Recovery Report Requirements Checklist (MG-3054)

**Purpose**: Unit tests for the requirements of the workspace recovery report
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about implementation.

## Match definition

- [ ] CHK001 - Is "equals the last committed revision" defined as checkable conditions? [Clarity, Spec §FR-001]
- [ ] CHK002 - Is it stated where the branch head is read from, so a reused head is still checked? [Clarity, Clarifications]
- [ ] CHK003 - Is the compared fingerprint named (envelope, not only score)? [Clarity, Clarifications]

## Content of the report

- [ ] CHK004 - Are the identifying facts (branch, version id and number, time and its zone) listed? [Completeness, Spec §FR-002]
- [ ] CHK005 - Are all kinds of items outside the recovered workspace listed, for both a recovered and a read-only open? [Completeness, Spec §FR-003, Edge Cases]
- [ ] CHK006 - Are the failed-check names and their order defined for a mismatch? [Clarity, Spec §FR-005]

## Safety and scope

- [ ] CHK007 - Is read-only behaviour stated (no send, resume, delete, store, provider) and repeatability measurable? [Completeness, Spec §FR-004, SC-001]
- [ ] CHK008 - Is the unreadable-head case given an outcome? [Edge Case, Spec §Edge Cases]
- [ ] CHK009 - Is the GUI display marked as a split and kept out of this feature's requirements? [Scope, Spec §FR-006, Assumptions]

## Acceptance

- [ ] CHK010 - Are the planted mismatches defined and counted, including a false match claim the check must reject? [Measurability, Spec §SC-003]
