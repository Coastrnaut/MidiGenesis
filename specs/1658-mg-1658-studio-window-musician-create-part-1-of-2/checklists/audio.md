# Audio Level Requirements Quality Checklist

**Purpose**: Check measure, provenance, placement, trigger, refusal and accessibility requirements before tasks
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text good enough; it does not mean the code is done.

## Measure

- [x] CHK001 - Is the per-bar level defined exactly (RMS over which samples, dB reference, floor)? [Clarity, Spec §FR-001]
- [x] CHK002 - Are bar time boundaries defined for songs with tempo changes? [Coverage, Spec §Edge Cases]
- [x] CHK003 - Is the set of listed bars defined? [Completeness, Spec §Clarifications, Edge Cases]

## Provenance

- [x] CHK004 - Are the SoundFont and every render setting to show listed? [Completeness, Spec §FR-003]
- [x] CHK005 - Is the caption text fixed word for word? [Clarity, Spec §FR-003]

## Placement and scope

- [x] CHK006 - Is "beside, never replacing" stated with where the view lives and what stays unchanged? [Clarity, Spec §FR-004]
- [x] CHK007 - Is the exclusion of an audio tension curve stated? [Scope, Spec §FR-006]

## Trigger and staleness

- [x] CHK008 - Is it stated that only the explicit command renders, and what a song change does? [Completeness, Spec §FR-005, US1-3]
- [x] CHK009 - Is mute/solo handling in the render stated? [Gap, Spec §Clarifications]

## Refusals

- [x] CHK010 - Do the no-SoundFont and failed-render cases have fixed texts and say nothing is rendered or kept? [Completeness, Spec §US1-2, Edge Cases]

## Accessibility

- [x] CHK011 - Are text equivalents of the curve and accessible names required? [Accessibility, Spec §FR-007]

## Notes

- Reviewed 2026-12-20 against spec (with Clarifications), plan and contracts/audio-level.md: all 11 items met.
