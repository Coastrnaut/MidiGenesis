# A/B Playback Requirements Quality Checklist: MG-500

**Purpose**: Reviewer-owned unit tests for the requirements of MG-500 (transport boundary, no stale audio, one sound
source, identical settings, keyboard access, honest evidence labels)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. Generated items are left unchecked.

## Requirement Completeness

- [ ] CHK001 - Are all aligned settings (channel, program, mute, solo, volume, pan, preview mix) enumerated? [Completeness, Spec §FR-002]
- [ ] CHK002 - Is the treatment of tracks only in the candidate specified? [Completeness, Spec §FR-002]
- [ ] CHK003 - Are both output paths (in-app and external MIDI) covered by the switch requirements? [Completeness, Spec §FR-004, §FR-006]

## Requirement Clarity

- [ ] CHK004 - Is "transport boundary" defined as an ordered stop, load, seek, play sequence? [Clarity, Clarifications]
- [ ] CHK005 - Is "same position" defined in ticks through each side's tempo map, with clamping at the end? [Clarity, Spec §FR-004]
- [ ] CHK006 - Is "stale" defined with its trigger, its effects and how it ends? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK007 - Is aligning B's instruments consistent with not hiding a candidate's instrument change (reported in words)? [Consistency, Clarifications]
- [ ] CHK008 - Are the one-sound-source rules consistent with MG-512/MG-523 behaviour? [Consistency, Spec §FR-001, §FR-006]

## Acceptance Criteria Quality

- [ ] CHK009 - Is the switch position tolerance quantified? [Measurability, Spec §SC-001]
- [ ] CHK010 - Is "no stale audio" measurable with logical playback, fingerprints and the mock output? [Measurability, Spec §SC-003..005]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Are nothing-loaded, same-side switch, beyond-end, disconnected output and preemption cases covered? [Coverage, Spec Edge Cases]
- [ ] CHK012 - Is the paused-switch scenario defined? [Coverage, Spec US1 scenario 2]

## Non-Functional Requirements

- [ ] CHK013 - Is the absence of speaker, hardware or human listening claims explicit? [Coverage, Spec §NFR-002]
- [ ] CHK014 - Are keyboard access and noncolour state wording required for the panel? [Coverage, Spec US4, §FR-007]
- [ ] CHK015 - Is the no-write guarantee for song, candidate and mixer stated? [Coverage, Spec §FR-008]
- [ ] CHK016 - Is the Qt-free planning constraint stated? [Completeness, Spec §NFR-001]

## Dependencies and Assumptions

- [ ] CHK017 - Are dependencies on MG-512, MG-516, MG-518 and MG-523 named? [Dependency, Spec header]
- [ ] CHK018 - Is the instrument backend assumption (host-provided; oscillator in tests) documented? [Assumption]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Left unchecked for the lead (18 items).
