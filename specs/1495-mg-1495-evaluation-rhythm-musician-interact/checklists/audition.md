# Accent Audition Requirements Checklist: MG-1495

**Purpose**: Unit tests for the requirements of the accent-shift audition (no mutation, audibility, accent rule)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the accent pattern defined (what is averaged, over which notes, per which positions and meters)? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the velocity rule of the audition copy given as a formula with its bounds? [Completeness, Spec §FR-002]
- [x] CHK003 - Is what the audition returns (shift, changed count, audio, copy) listed? [Completeness, Spec §FR-003, §FR-006]

## Requirement Clarity

- [x] CHK004 - Is the direction of the shift (positive = later) stated? [Clarity, Spec §US1 scenario 1]
- [x] CHK005 - Is "the MIDI stays unchanged" made precise (notes, velocities, exported bytes, nothing written)? [Clarity, Spec §FR-004, §SC-002]
- [x] CHK006 - Is "heard" quantified? [Clarity, Spec §SC-001]

## Requirement Consistency

- [x] CHK007 - Do the rounding and off-grid clarifications agree with FR-002? [Consistency, Spec §Clarifications]
- [x] CHK008 - Is the shift-0 / whole-bar scenario consistent with the wrap rule? [Consistency, Spec §US1 scenario 3, §Edge Cases]

## Scenario and Edge Case Coverage

- [x] CHK009 - Are the empty song, flat accents, unplayed positions, other meters and velocity bounds addressed? [Coverage, Spec §Edge Cases]
- [x] CHK010 - Is the render failure path specified? [Exception Flow, Spec §FR-005]
- [x] CHK011 - Is mute and solo behaviour specified? [Coverage, Spec §Clarifications]

## Non-Functional, Dependencies and Assumptions

- [x] CHK012 - Are offline operation and the built-in synthesizer stated (no network or external program)? [Non-Functional, Spec §FR-003]
- [x] CHK013 - Is the out-of-scope surface (studio button, CLI) stated? [Assumption, Spec §Assumptions]
- [x] CHK014 - Is "no existing value changes" measurable? [Measurability, Spec §SC-004]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
