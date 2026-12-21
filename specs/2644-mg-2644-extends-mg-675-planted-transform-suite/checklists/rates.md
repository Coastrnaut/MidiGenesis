# Rates and label identity Checklist: Error rates of the motif detectors on planted songs

**Purpose**: Tests whether the requirements about rates, labels, voices and section reorder are written well
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means a reviewer found the requirement good enough; it does not mean the work is done.

## Rates

- [ ] CHK001 Are "found" and "false positive" defined so that two people would count the same? [Clarity, Spec Words used here]
- [ ] CHK002 Is the treatment of refused and coincident cases stated for each rate? [Completeness, Spec §FR-001, Edge Cases]
- [ ] CHK003 Is the kind and level of the interval stated? [Clarity, Spec §FR-001, Assumptions]
- [ ] CHK004 Is the dependence between the sizes of one song dealt with? [Coverage, Spec §FR-003]
- [ ] CHK005 Is it defined which wrong passage is used, so that the rate can be made again? [Clarity, Spec Clarifications]
- [ ] CHK006 Is the result for a rate with no cases defined? [Edge Case, Spec Edge Cases]
- [ ] CHK007 Do the numbers in SC-001 agree with the songs, transforms and sizes named elsewhere? [Consistency, Spec §SC-001]

## Labels and findings

- [ ] CHK008 Is it stated which kinds of events (notes, chords, tempos, sections) a label must account for? [Completeness, Spec §FR-004]
- [ ] CHK009 Are the label errors that must be caught listed? [Coverage, Spec US2-3]
- [ ] CHK010 Is "holds" defined without using the detector? [Clarity, Spec Words used here, §FR-006]
- [ ] CHK011 Is the meaning of the voices top, middle and lowest defined for a passage planted alone in a part? [Clarity, Spec §FR-005]

## Section reorder

- [ ] CHK012 Are changes at the start of a section, inside it and after the last section all covered? [Coverage, Spec Edge Cases]
- [ ] CHK013 Do the undo requirement and the edge case about needless statements agree? [Consistency, Spec §FR-009]
- [ ] CHK014 Is it stated what stays unchanged for old plans, labels and songs? [Completeness, Spec §FR-011]

## General

- [ ] CHK015 Does the spec say what the report does not show? [Completeness, Spec §FR-007]
- [ ] CHK016 Is it stated where the report is kept and how a stale one is noticed? [Completeness, Spec §FR-012]
