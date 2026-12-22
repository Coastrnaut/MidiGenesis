# Music Identity Requirements Checklist (MG-3052)

**Purpose**: Unit tests for the requirements of the music identity and cosmetic-only mark
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about implementation.

## Definitions

- [ ] CHK001 - Is the list of cosmetic fields closed and stated in one place? [Clarity, Spec §FR-001, Assumptions]
- [ ] CHK002 - Is the music identity defined so it cannot be confused with the existing score hash? [Clarity, Clarifications]
- [ ] CHK003 - Is the cosmetic-only rule stated with every hash it compares, against which parent? [Completeness, Spec §FR-002]
- [ ] CHK004 - Are the first version and merge versions covered by the rule? [Edge Case, Spec §Edge Cases]
- [ ] CHK005 - Is it stated whether mute, solo, program, channel and lock changes are cosmetic, consistently between Edge Cases and Assumptions? [Consistency, Spec §Edge Cases, Assumptions]

## Ids and surface

- [ ] CHK006 - Is "keeps every id" checkable with a named comparison and expected result? [Measurability, Spec §FR-003]
- [ ] CHK007 - Is the surface named and are existing fields stated unchanged? [Completeness, Spec §FR-004]
- [ ] CHK008 - Is it stated that nothing new is stored and that replay is unchanged? [Completeness, Spec §FR-004, Edge Cases]

## Acceptance and planted cases

- [ ] CHK009 - Are the planted cases defined and do the success criteria count them? [Measurability, Spec §FR-005, SC-003]
- [ ] CHK010 - Do the success criteria name a test per scenario, including the note-change negative case? [Traceability, Spec §SC-001..003]
