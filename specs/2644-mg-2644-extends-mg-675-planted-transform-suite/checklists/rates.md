# Rates and label identity Checklist: Error rates of the motif detectors on planted songs

**Purpose**: Tests whether the requirements about rates, labels, voices and section reorder are written well
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means a reviewer found the requirement good enough; it does not mean the work is done.

## Rates

- [x] CHK001 Are "found" and "false positive" defined so that two people would count the same? [Clarity, Spec Words used here]
- [x] CHK002 Is the treatment of refused and coincident cases stated for each rate? [Completeness, Spec §FR-001, Edge Cases]
- [x] CHK003 Is the kind and level of the interval stated? [Clarity, Spec §FR-001, Assumptions]
- [x] CHK004 Is the dependence between the sizes of one song dealt with? [Coverage, Spec §FR-003]
- [x] CHK005 Is it defined which wrong passage is used, so that the rate can be made again? [Clarity, Spec Clarifications]
- [x] CHK006 Is the result for a rate with no cases defined? [Edge Case, Spec Edge Cases]
- [x] CHK007 Do the numbers in SC-001 agree with the songs, transforms and sizes named elsewhere? [Consistency, Spec §SC-001]

## Labels and findings

- [x] CHK008 Is it stated which kinds of events (notes, chords, tempos, sections) a label must account for? [Completeness, Spec §FR-004]
- [x] CHK009 Are the label errors that must be caught listed? [Coverage, Spec US2-3]
- [x] CHK010 Is "holds" defined without using the detector? [Clarity, Spec Words used here, §FR-006]
- [x] CHK011 Is the meaning of the voices top, middle and lowest defined for a passage planted alone in a part? [Clarity, Spec §FR-005]

## Section reorder

- [x] CHK012 Are changes at the start of a section, inside it and after the last section all covered? [Coverage, Spec Edge Cases]
- [x] CHK013 Do the undo requirement and the edge case about needless statements agree? [Consistency, Spec §FR-009]
- [x] CHK014 Is it stated what stays unchanged for old plans, labels and songs? [Completeness, Spec §FR-011]

## General

- [x] CHK015 Does the spec say what the report does not show? [Completeness, Spec §FR-007]
- [x] CHK016 Is it stated where the report is kept and how a stale one is noticed? [Completeness, Spec §FR-012]

## Notes

- Reviewed 2026-12-21. CHK008 failed (FR-004 did not say which kinds of events) and CHK011 failed (no rule for a copy that is
  alone in its part); FR-004 and FR-005 were changed and read again.
