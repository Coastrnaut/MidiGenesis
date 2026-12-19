# Requirements Quality Checklist: Lyric setting onto a melody (MG-1476)

**Purpose**: Unit tests for the requirements of the lyric setter (grouping rule, strong beat, 80% measure, left-out,
melody untouched)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Is the grouping constraint (consecutive, in order, from the first onset, covering to the last) fully stated? [Completeness, Spec §FR-002]
- [ ] CHK002 Is the optimisation order (stressed-on-strong, unstressed-off-strong, earlier shorter) fully stated? [Completeness, Spec §FR-003]
- [ ] CHK003 Are all report fields named? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK004 Is "strong beat" defined per metre, including onsets off the eighth grid? [Clarity, Spec §FR-004]
- [ ] CHK005 Is "earlier syllables shorter groups" defined unambiguously as a tie-break? [Clarity, Spec §FR-003, research R2]
- [ ] CHK006 Is how chords in the melody are read (one onset, highest pitch) defined? [Clarity, Edge Cases]

## Requirement Consistency

- [ ] CHK007 Do the left-out rule (FR-005) and the grouping coverage rule (FR-002) agree when syllables outnumber onsets? [Consistency]
- [ ] CHK008 Is the 80% share's denominator consistent between the clarifications and FR-006? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK009 Is the 80% bar tied to a stated condition on the melody (enough strong onsets)? [Measurability, Spec §US1]
- [ ] CHK010 Is the fail case (one per note) measurable on the same fixture? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [ ] CHK011 Are empty melody, no stress marks, over-long lyric, too many onsets and invalid text covered? [Coverage, Edge Cases]
- [ ] CHK012 Is "melody unchanged" stated as a requirement and a success criterion? [Coverage, Spec §US1-4, §SC-002]

## Non-Functional and Constraints

- [ ] CHK013 Are determinism, Qt-free core and no CHART/metric change stated? [Spec §FR-007]
- [ ] CHK014 Are size limits (syllables, onsets) stated? [Clarifications]
