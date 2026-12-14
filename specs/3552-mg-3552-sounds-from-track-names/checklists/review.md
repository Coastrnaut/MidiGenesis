# Review Checklist: Sounds from track names

**Purpose**: Quality of the requirements: what stays the same, refusals, what the person is told, and whether it can be decided
**Created**: 2026-12-13 with `/speckit-checklist`
**Feature**: [spec.md](../spec.md)

**Note**: An item is ticked when the requirement is well written, not when the work is done.

## Requirement Completeness

- [x] CHK001 Are all ways to choose a sound covered, also the assistant and an automatic search? [Completeness, Spec §FR-004, §Clarifications]
- [x] CHK002 Is the way back to "no program" a requirement of its own? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK003 Is it defined when a name counts as known: capital letters, numbers in front, plural, several known words? [Clarity, Spec §FR-001]
- [x] CHK004 Is "chosen" independent of the number of the sound? [Clarity, Spec §FR-004]
- [x] CHK005 Is the content of the remark given for known names, unknown names and a mixture? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK006 Do the clarifications, FR-004 and User Story 2 say the same about the piano? [Consistency]
- [x] CHK007 Do the drum rules in Clarifications and Edge Cases agree? [Consistency]

## Scenario Coverage

- [x] CHK008 Is it stated what a new part, a copy of the song and an export of single lanes do? [Coverage, Spec §Edge Cases]
- [x] CHK009 Are files in which only some tracks name a program covered? [Coverage, Spec §US1]

## Acceptance Criteria Quality

- [x] CHK010 Can "songs that name programs stay the same" be decided by comparing bytes? [Measurability, Spec §FR-006]

## Questions added in the run of its own (2026-12-13)

- [x] CHK011 Is it said what happens to the choice of a sound when two versions of a song are merged? [Gap, Coverage]
- [x] CHK012 Is the precedence named when a file names programs for some tracks only and a drum track has none? [Clarity, Spec Edge Cases]
- [x] CHK013 Are the remarks countable: one remark per opening, with the number of tracks? [Measurability, Spec FR-005]

## Notes

Reviewed on 2026-12-13, each item against spec, plan and contracts. CHK003 was open at first: FR-001 now defines when a name counts as known. All others were met as written.

Run of its own on 2026-12-13, every item from the start. CHK011 was open and is answered by amendment 001. All others are met.
