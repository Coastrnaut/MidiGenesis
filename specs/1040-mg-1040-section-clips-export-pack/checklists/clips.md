# Clip Requirements Checklist: section clips in the production MIDI pack (MG-1040)

**Purpose**: Unit tests for the requirements text of MG-1040
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfactory; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are both ways to request a clip (bar range, section label) specified with their fields? [Completeness, Spec §FR-001]
- [x] CHK002 Is every refusal reason of an invalid range listed? [Completeness, Spec §FR-007, §US2]
- [x] CHK003 Are all stems.json v3 clip fields named? [Completeness, Spec §FR-006]
- [x] CHK004 Is the conductor content of a clip file specified (state at start, changes inside)? [Completeness, Spec §FR-002]
- [x] CHK005 Is the checklist text for clips required? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK006 Is the region boundary rule (half-open) stated for notes and events at exactly the end? [Clarity, Spec §Clarifications, §Edge Cases]
- [x] CHK007 Are "tail" and "pickup" defined by note start and end relative to the region? [Clarity, Spec §FR-003]
- [x] CHK008 Is the sustain edge rule quantified with exact local ticks? [Clarity, Spec §FR-005]
- [x] CHK009 Is the clip folder naming rule (safe name, uniqueness) defined? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK010 Do the US1 tick values follow from the stated fixture (4/4, 480 PPQ, bars 9-16)? [Consistency, Spec §US1]
- [x] CHK011 Is "nothing is written" on refusal consistent with the staging behavior of the export? [Consistency, Spec §US2, §FR-007]
- [x] CHK012 Is "no byte change without clips" consistent with the stems.json version bump? [Consistency, Spec §FR-008]
- [x] CHK013 Is the edge-case statement on controllers consistent with FR-005 and the Clarifications? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK014 Are success criteria expressed as exact counts or percentages? [Measurability, Spec §SC-001..SC-004]
- [x] CHK015 Are planted wrong values named (tail not cut, fabricated pickup, wrong length)? [Measurability, Spec §FR-009]
- [x] CHK016 Is "no stuck note" defined measurably? [Measurability, Spec §FR-004, §US1-4]

## Scenario and Edge Case Coverage

- [x] CHK017 Is a clip inside a song with tempo and meter changes covered? [Coverage, Spec §US3]
- [x] CHK018 Are notes exactly at the clip start or end and tracks empty in the region covered? [Edge Case, Spec §Edge Cases]
- [x] CHK019 Is the independent oracle's acceptance of older stems.json versions stated? [Coverage, Spec §Clarifications]

## Dependencies and Assumptions

- [x] CHK020 Are the predecessor (MG-1039), the S16 order and the deferred UI exposure stated? [Dependency, Spec §Input, §Assumptions]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
- Review 2026-12-09: 20/20 met after one fix: CHK003 (FR-006 now names every clip field of the data model).
