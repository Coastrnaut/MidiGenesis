# Energy Velocity Requirements Checklist: Section ENERGY ramps note velocities

**Purpose**: Unit tests for the requirements of MG-894 (behaviour, hash versioning, no-peek fixtures, grammar agreement, acceptance)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the implementation is done.

## Requirement Completeness

- [x] CHK001 - Is the velocity factor stated as an exact formula with its neutral point and its values at energy 0 and 1? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the interpolation position t of a note inside a section defined, including notes at the section start? [Completeness, Spec §FR-001]
- [x] CHK003 - Is the order of the energy factor relative to TENSION dynamics, rounding and the 1..127 clamp specified? [Completeness, Spec §FR-002]
- [x] CHK004 - Are the notes the factor acts on (tracks, engine/THEME/PHRASE notes, drums) enumerated? [Completeness, Spec §Clarifications]
- [x] CHK005 - Are the plans that must stay byte-identical enumerated (no ENERGY, constant 0.5, ramps starting at 0.5)? [Completeness, Spec §FR-003]
- [x] CHK006 - Is the treatment of committed hashes that change (listing, version note, determinism pins never changed in place) specified? [Completeness, Spec §FR-009]
- [x] CHK007 - Is the change to the passed MG-653 test scenario stated as an explicit requirement of this feature? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK008 - Is "mean note velocity of a section" defined for both the compiled song and the exported MIDI file? [Clarity, Spec §Clarifications]
- [x] CHK009 - Is "no dead zone" made measurable as strict increase over every adjacent pair of a named grid? [Clarity, Spec §FR-004]
- [x] CHK010 - Is the export route (command, host, format, seed) named so the export acceptance can be reproduced? [Clarity, Spec §Clarifications]
- [x] CHK011 - Is the hand-built grid fixture described concretely enough (key, tempo, meter, harmony, engines) to be rebuilt? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK012 - Is the constant case (ENERGY a) consistent with the ramp case (ENERGY a TO a, and the start of a ramp from a)? [Consistency, Spec §US2]
- [x] CHK013 - Is the drum behaviour (pattern from MG-653 thresholds plus the new factor) consistent between Clarifications, FR-006 and Edge Cases? [Consistency, Spec §FR-006]
- [x] CHK014 - Do the grammar-text requirement and the formula in FR-001 state the same numbers? [Consistency, Spec §FR-008, §US4]
- [x] CHK015 - Is the legacy full-song engine explicitly kept out of scope so its hashes are not expected to change? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK016 - Does every success criterion carry a count or threshold (10 of 10 pairs, 0 softer notes, 2 of 2 ramps, 3 of 3 neutral plans, 0 unlisted hash changes)? [Measurability, Spec §SC-001..SC-005]
- [x] CHK017 - Are the named tests of the acceptance line (core.r6_energy_velocity_monotone, cli.r6_energy_velocity_export) tied to the stories they prove? [Traceability, Spec §US1-US4, §SC-006]
- [x] CHK018 - Is the clamp exclusion (fixtures must not sit at 1 or 127) stated so a strict-increase failure cannot be hidden by clamping? [Measurability, Spec §Edge Cases]

## Scenario and Edge Case Coverage

- [x] CHK019 - Are falling ramps (a > b) covered as well as rising ones? [Coverage, Spec §US2]
- [x] CHK020 - Are empty or zero-length sections and drum thresholds that add soft hits addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK021 - Are track-level PARAM energy and PARAM energy_velocity interactions with the section factor specified? [Edge Case, Spec §Edge Cases, §FR-006]
- [x] CHK022 - Is it stated that only velocities change (onsets, durations, pitches, channels, counts unchanged)? [Coverage, Spec §FR-007]

## Non-Functional, Dependencies and Constraints

- [x] CHK023 - Is the research no-peek rule (no R6-004 songs, E03 output or out/r6-holdout read, rendered or measured) a requirement, not only a note? [Constraint, Spec §FR-011]
- [x] CHK024 - Are the Qt-free core and offline/no-provider constraints stated? [Constraint, Spec §FR-012]
- [x] CHK025 - Are dependencies (MG-653, MG-637, MG-651/652) and the MG-769 ordering documented? [Dependency, Spec §Assumptions]
- [x] CHK026 - Is the reversible lead decision on the curve recorded with its rationale and how a later change would be handled? [Assumption, Spec §Clarifications, §Assumptions]
- [x] CHK027 - Is the case of an existing test pinned on R6-004 songs failing after the change addressed without reading those songs? [Gap, Plan §Design 6]

## Notes

- Evaluated by the feature agent 2026-12-06: CHK002 (t formula added to FR-001) and CHK027 (R6-004 pinned-test edge case added to the spec) were fixed in the spec first; all 27 met after the fixes.
