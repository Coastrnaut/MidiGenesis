# Loop Region Requirements Quality Checklist: MG-501

**Purpose**: Reviewer-owned unit tests for the requirements of MG-501 (exact tick/time map, no unrelated audio
changes, A/B interplay, keyboard access, honest evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. Generated items are left unchecked.

## Requirement Completeness

- [x] CHK001 - Are the bar numbering (1-based, inclusive) and the lead-in/lead-out units (whole bars) defined? [Completeness, Spec §FR-001]
- [x] CHK002 - Are all four tick bounds and their seconds part of the loop region definition? [Completeness, Spec Key Entities]
- [x] CHK003 - Is the behaviour on apply (loop range plus start position) fully specified? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK004 - Is it clear whether the loop repeats the selected bars or the whole window? [Clarity, Clarifications]
- [x] CHK005 - Is the time conversion that defines seconds named (same as the transport)? [Clarity, Spec §FR-002, Clarifications]
- [x] CHK006 - Is "unrelated audio change" defined in checkable terms? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK007 - Is loop behaviour across A/B switches consistent with MG-500's same-tick rule? [Consistency, Spec §FR-005]
- [x] CHK008 - Is the refusal of loops on the external MIDI path consistent with MG-500's output model? [Consistency, Spec Edge Cases]

## Acceptance Criteria Quality

- [x] CHK009 - Are tick exactness and the seconds tolerance quantified? [Measurability, Spec §SC-001]
- [x] CHK010 - Is "no unrelated audio change" measurable (renders, loads, fingerprint, inputs)? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are clamping at both song ends and windows crossing tempo and meter changes covered? [Coverage, Spec US1]
- [x] CHK012 - Are invalid bars, invalid lead counts, unloaded/stale audition and external output covered with error codes? [Coverage, Spec Edge Cases]
- [x] CHK013 - Is the refused-request behaviour (previous loop kept) specified? [Coverage, Spec §FR-004]

## Non-Functional Requirements

- [x] CHK014 - Are keyboard-operable inputs and a worded loop description required? [Coverage, Spec US4, §FR-006]
- [x] CHK015 - Is the absence of listening claims explicit? [Coverage, Spec §NFR-002]
- [x] CHK016 - Is the loop explicitly session-only (not saved with the project)? [Clarity, Clarifications]

## Dependencies and Assumptions

- [x] CHK017 - Are dependencies on MG-512, MG-513/525 and MG-500 named? [Dependency, Spec header]
- [x] CHK018 - Is the default lead-in/lead-out of one bar recorded as an assumption? [Assumption]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Left unchecked for the lead (18 items).
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; playback evidence labelled logical, actual render or mock; nothing listened to; panels undocked and A/B controller not yet wired to the main transport (MG-511 journey)
