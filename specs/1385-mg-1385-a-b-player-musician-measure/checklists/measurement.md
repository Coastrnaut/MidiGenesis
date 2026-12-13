# Measurement honesty and accessibility requirements: How a measurement moves through the sections

**Purpose**: Are the rules for values, gaps and reading aloud written well enough to build?
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written, not that the code is done.

## Completeness

- [x] CHK001 Is it stated what one entry contains? [Completeness, Spec FR-001, Key Entities]
- [x] CHK002 Is a reason required for every unmeasured entry? [Completeness, Spec FR-003, SC-004]
- [x] CHK003 Is it defined which notes belong to a section? [Completeness, Spec Assumptions]

## Clarity

- [x] CHK004 Is "chosen metric" defined, also before a choice? [Clarity, Spec FR-004, Clarifications]
- [x] CHK005 Is a real 0 told apart from an unmeasured entry? [Clarity, Spec Edge Cases]

## Coverage

- [x] CHK006 Are songs without sections and sections of one version covered? [Coverage, Spec Edge Cases]
- [x] CHK007 Are measurements that need several sections covered? [Coverage, Spec Edge Cases]
- [x] CHK008 Is the empty drawing covered? [Coverage, Spec Edge Cases]
- [x] CHK009 Is the upper limit of shown measurements given? [Coverage, Spec Edge Cases]

## Consistency and accessibility

- [x] CHK010 Do the units match those of the existing list? [Consistency, Spec FR-006]
- [x] CHK011 Is a text form required beside the drawing, without meaning by colour alone? [Accessibility, Spec FR-005]
- [x] CHK012 Is a judgement of quality excluded? [Consistency, Spec FR-006]

## Notes

- `/speckit-implement` reads these markers and does not change them.
- Review 2026-12-12 (feature agent): 11 of 12 met as written; CHK008 (a drawing without any value) was a gap and the spec now has an edge case for it.
