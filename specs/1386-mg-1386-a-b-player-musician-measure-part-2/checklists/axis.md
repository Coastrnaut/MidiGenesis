# Axis and interaction requirements: Compare two songs by beats or by time

**Purpose**: Are the rules for the two axes and for working on them written well enough to build?
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written, not that the code is done.

## Completeness

- [x] CHK001 Are both axes and the first choice defined? [Completeness, Spec FR-001]
- [x] CHK002 Is it stated what is redrawn, including the marks? [Completeness, Spec FR-002]
- [x] CHK003 Are zoom, scroll and choosing defined for both axes? [Completeness, Spec FR-004, FR-005]

## Clarity

- [x] CHK004 Is the horizontal place in the time view defined by seconds with one scale? [Clarity, Spec FR-003]
- [x] CHK005 Is "at the same place" given a limit? [Measurability, Spec SC-001]

## Coverage

- [x] CHK006 Are tempo changes and different time signatures covered? [Coverage, Spec Edge Cases]
- [x] CHK007 Are missing songs and new songs in the panel covered? [Coverage, Spec Edge Cases]
- [x] CHK008 Is a chosen section covered across a switch? [Coverage, Spec Edge Cases]

## Consistency and accessibility

- [x] CHK009 Is the beat view protected from changes, with a check? [Consistency, Spec FR-007, SC-002]
- [x] CHK010 Are keyboard use, the spoken name and the text for the axis required? [Accessibility, Spec FR-006]
- [x] CHK011 Are the other timeline windows clearly out of scope? [Scope, Spec Assumptions]

## Notes

- `/speckit-implement` reads these markers and does not change them.
- Review 2026-12-12 (feature agent): 10 of 11 met as written; CHK008 (a chosen section across a switch) was a gap and the spec now has an edge case for it.
