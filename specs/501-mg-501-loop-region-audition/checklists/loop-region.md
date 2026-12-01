# Loop Region Requirements Quality Checklist: MG-501

**Purpose**: Reviewer-owned unit tests for the requirements of MG-501 (exact tick/time map, no unrelated audio
changes, A/B interplay, keyboard access, honest evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. Generated items are left unchecked.

## Requirement Completeness

- [ ] CHK001 - Are the bar numbering (1-based, inclusive) and the lead-in/lead-out units (whole bars) defined? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are all four tick bounds and their seconds part of the loop region definition? [Completeness, Spec Key Entities]
- [ ] CHK003 - Is the behaviour on apply (loop range plus start position) fully specified? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK004 - Is it clear whether the loop repeats the selected bars or the whole window? [Clarity, Clarifications]
- [ ] CHK005 - Is the time conversion that defines seconds named (same as the transport)? [Clarity, Spec §FR-002, Clarifications]
- [ ] CHK006 - Is "unrelated audio change" defined in checkable terms? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK007 - Is loop behaviour across A/B switches consistent with MG-500's same-tick rule? [Consistency, Spec §FR-005]
- [ ] CHK008 - Is the refusal of loops on the external MIDI path consistent with MG-500's output model? [Consistency, Spec Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK009 - Are tick exactness and the seconds tolerance quantified? [Measurability, Spec §SC-001]
- [ ] CHK010 - Is "no unrelated audio change" measurable (renders, loads, fingerprint, inputs)? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Are clamping at both song ends and windows crossing tempo and meter changes covered? [Coverage, Spec US1]
- [ ] CHK012 - Are invalid bars, invalid lead counts, unloaded/stale audition and external output covered with error codes? [Coverage, Spec Edge Cases]
- [ ] CHK013 - Is the refused-request behaviour (previous loop kept) specified? [Coverage, Spec §FR-004]

## Non-Functional Requirements

- [ ] CHK014 - Are keyboard-operable inputs and a worded loop description required? [Coverage, Spec US4, §FR-006]
- [ ] CHK015 - Is the absence of listening claims explicit? [Coverage, Spec §NFR-002]
- [ ] CHK016 - Is the loop explicitly session-only (not saved with the project)? [Clarity, Clarifications]

## Dependencies and Assumptions

- [ ] CHK017 - Are dependencies on MG-512, MG-513/525 and MG-500 named? [Dependency, Spec header]
- [ ] CHK018 - Is the default lead-in/lead-out of one bar recorded as an assumption? [Assumption]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Left unchecked for the lead (18 items).
