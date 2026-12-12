# Playback Checklist: what a switch between A and B keeps

**Purpose**: Review whether the switching and accessibility requirements are complete and measurable
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written, not that the code is done.

## Completeness and clarity

- [x] CHK001 Are both choices named exactly, with the one a new studio starts with? [Clarity, Spec FR-001]
- [x] CHK002 Is the zero point of "elapsed time" defined? [Clarity, Spec Assumptions, Clarifications]
- [x] CHK003 Are the moments listed at which the choice must not change? [Completeness, Spec FR-004]
- [x] CHK004 Is the spoken and visible form of the choice required, without relying on colour? [Accessibility, Spec FR-006]

## Edge cases

- [x] CHK005 Are the end of the shorter side, the start bar and a loop each given one defined landing? [Coverage, Spec Edge Cases]
- [x] CHK006 Is it defined what changing the choice does while the music plays? [Coverage, Spec FR-007]

## Consistency and measurability

- [x] CHK007 Is today's behaviour protected by a requirement that can be checked? [Consistency, Spec FR-003, SC-003]
- [x] CHK008 Is the allowed difference of a landing given as a number? [Measurability, Spec SC-001]
- [x] CHK009 Do the external MIDI output and the in-app sound follow the same rule? [Consistency, Spec Assumptions]

## Notes

- `/speckit-implement` reads these markers and does not change them.
- Review 2026-12-12 (feature agent): 9 of 9 met; the zero point of elapsed time and the loop rule were gaps closed in the clarify step.
