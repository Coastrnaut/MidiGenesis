# Review Checklist: Every engine of a part, with its bars

**Purpose**: Quality of the requirements: what stays the same, refusals, what the person is told, and whether it can be decided
**Created**: 2026-12-13 with `/speckit-checklist`
**Feature**: [spec.md](../spec.md)

**Note**: An item is ticked when the requirement is well written, not when the work is done.

## Requirement Completeness

- [x] CHK001 Are all ways covered in which bars get another engine: plan, assistant, window, variant, edit placed again? [Completeness, Spec §FR-003]
- [x] CHK002 Is it stated when no list is shown? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK003 Is it clear from which number bars are counted and whether the last one is included? [Clarity, Spec §FR-001]
- [x] CHK004 Is it stated which engine bars without notes, theme bars and silent bars have? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK005 Do FR-001 (list when the engine was only renamed) and FR-004 (same answer as before) agree? [Consistency]

## Scenario Coverage

- [x] CHK006 Are moved sections, songs without a plan and unreadable records covered? [Coverage, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK007 Can "each bar once" be decided from the answer alone? [Measurability, Spec §SC-001]

## Questions added in the run of its own (2026-12-13)

- [x] CHK008 Is it said what becomes of the record when two versions of a song are merged? [Gap, Spec FR-003]
- [x] CHK009 Is it said which bars a regeneration counts for when locked notes stay inside a bar? [Clarity, Spec FR-003]

## Notes

Reviewed on 2026-12-13, each item against spec, plan and contracts. CHK005 was open at first: FR-004 now says which parts are meant. All others were met as written.

Run of its own on 2026-12-13, every item from the start, against the spec, the data model and the code. CHK008 and CHK009 were open: the data model now answers CHK009, and CHK008 showed a fault in the code (amendment 001). All others are met.
