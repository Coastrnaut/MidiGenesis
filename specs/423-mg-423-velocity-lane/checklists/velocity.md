# Requirements Quality Checklist: MG-423 Velocity lane

**Purpose**: Reviewer audit of the MG-423 requirements (bounds 1..127, note identity, ramps, audition updates, locks, regressions, keyboard access, durability, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean implementation is complete. Items are left unchecked for the lead.

## Requirement Completeness

- [ ] CHK001 - Are the bar contents and the selected/editable/context states (with non-colour cues) specified? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are both group-drag modes (differences kept; per-note with Alt) defined with their limits? [Completeness, Spec §FR-002, US1/AC2]
- [ ] CHK003 - Is the ramp mapping (time-linear, rounding rule, affected notes, equal starts) fully defined? [Completeness, Spec §FR-003, Clarifications]
- [ ] CHK004 - Are all audition events (press, change, release, cancel, focus loss, destruction) specified? [Completeness, Spec §FR-006]
- [ ] CHK005 - Are keyboard commands and their step sizes listed? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK006 - Is "preserve note identity" defined as unchanged ID, track, start, length, pitch and articulation? [Clarity, Spec §FR-004]
- [ ] CHK007 - Is the 1..127 range justified against MIDI velocity 0 (note-off)? [Clarity, research.md]
- [ ] CHK008 - Is the hit rule for overlapping bars at one tick unambiguous? [Clarity, Edge Cases]

## Requirement Consistency

- [ ] CHK009 - Is the lane's new per-note velocity edit consistent with the existing uniform velocity keys (MG-414 unchanged)? [Consistency, Spec §NFR-003, Clarifications]
- [ ] CHK010 - Are the lane's editable/context rules consistent with the roll's focus and multi-track scopes? [Consistency, Clarifications]
- [ ] CHK011 - Is cancellation consistent with MG-421 (pre-press selection restored)? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK012 - Are sample sizes and thresholds stated for bounds, identity, ramps and audition sequences? [Measurability, Spec §SC-001..SC-003]
- [ ] CHK013 - Is undo exactness measurable (byte-identical)? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK014 - Are empty lanes, locked notes, lock races and no-op drags covered? [Coverage, Edge Cases]

## Non-Functional Requirements

- [ ] CHK015 - Is the edit sink the only write path (one undo step / one workspace version)? [Durability, Spec §FR-008]
- [ ] CHK016 - Is it explicit that no network access or persistence is involved and audition uses the existing output only? [Privacy/Offline, Spec §NFR-002]
- [ ] CHK017 - Are accessible descriptions and keyboard equivalents specified for the lane? [Accessibility, Spec §FR-007, plan]
- [ ] CHK018 - Is preservation of prior roll behaviour stated with regression coverage? [Regression, Spec §NFR-003]
- [ ] CHK019 - Is human control explicit (only the musician's gestures change velocities)? [Human control, Data ownership]
- [ ] CHK020 - Is it explicit that audition tests use a recording output and make no listening or device claims? [Evidence, Clarifications]

## Dependencies and Assumptions

- [ ] CHK021 - Are dependencies on the MG-416 audition seam, MG-421 bridge and sources S614/S615 documented? [Dependency, Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
