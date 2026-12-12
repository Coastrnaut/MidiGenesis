# Determinism and Compatibility Requirements Checklist: Renaming leaves realised notes unchanged

**Purpose**: Unit tests for the requirements on seed keys, rename stability and output compatibility
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean code is done.

## Requirement Completeness

- [ ] CHK001 - Are both key modes defined with the exact key they produce? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are all per-cell random steps covered by the mode (engine, variation, tension, tension shape)? [Completeness, Spec §FR-004]
- [ ] CHK003 - Is "canonical MIDI" defined, including how names and markers are normalised? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK004 - Is "realised note" defined by its compared fields? [Clarity, Spec §FR-002]
- [ ] CHK005 - Is the section index of a repeated section defined? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK006 - Do the default mode, SC-003 and the assumption about fixture hashes agree? [Consistency, Spec §FR-001, §SC-003]
- [ ] CHK007 - Is US1 scenario 3 (name keys change notes) consistent with keeping `name` as the default? [Consistency, Spec §US1]

## Scenario and Edge Coverage

- [ ] CHK008 - Is reordering tracks or sections addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK009 - Is how a person selects the mode (core option only, CLI later) documented? [Gap]
- [ ] CHK010 - Is the one-cell edit scenario bounded to one track and one section? [Coverage, Spec §US2]

## Acceptance Criteria Quality

- [ ] CHK011 - Does each SC name the planted failure it catches? [Measurability, Spec §SC-001..SC-003]
- [ ] CHK012 - Is the test plan and seed fixed in the requirements? [Measurability, Spec §Clarifications]
