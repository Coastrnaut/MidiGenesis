# Lock Check Report Requirements Checklist (MG-3060)

**Purpose**: Unit tests for the requirements of the channel in the lock check report
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about implementation.

## Clarity

- [ ] CHK001 - Is it stated which channel is meant and how its values are shown? [Clarity, Clarifications]
- [ ] CHK002 - Are the named settings and their order closed and stated once? [Clarity, Spec §FR-002]
- [ ] CHK003 - Is the exact text form of the report consistent between the user stories, FR-002 and the success criteria? [Consistency, Spec §US1, FR-002, SC-001]

## Coverage

- [ ] CHK004 - Is the entering-bars rule bounded (which locks, which tracks, which gate)? [Completeness, Spec §FR-003, Edge Cases]
- [ ] CHK005 - Is the merge path covered? [Coverage, Spec §FR-004]
- [ ] CHK006 - Are undo, redo, restore and exempted locks addressed? [Edge Case, Spec §Edge Cases]

## Compatibility

- [ ] CHK007 - Is it stated that existing refusal texts and codes stay valid for current readers? [Consistency, Spec §FR-006]
- [ ] CHK008 - Is the effect on stored projects stated? [Completeness, Spec §Edge Cases]

## Acceptance

- [ ] CHK009 - Are the planted cases defined and counted? [Measurability, Spec §FR-005, SC-003]
- [ ] CHK010 - Do the success criteria name a test per story, with negative cases? [Traceability, Spec §SC-001..003]
