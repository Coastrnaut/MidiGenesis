# Album Check Proof Checklist: The album loop's palette, motif and order checks are proven

**Purpose**: Validate that the requirements are complete and clear enough to build from
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the requirement text was reviewed and found good. It doesn't mean that the work is done.

## Requirement Completeness

- [X] CHK001 Are the expected items of the good and the bad plan counted? [Completeness, Spec §SC-001, §SC-002]
- [X] CHK002 Is it said which check items must stay untouched by a bad plan? [Completeness, Spec §FR-002]
- [X] CHK003 Is the one product correction named, with what it doesn't change? [Completeness, Spec §FR-005, §Clarifications]

## Requirement Clarity

- [X] CHK004 Is the scale of the percentile given? [Clarity, Spec §FR-005]
- [X] CHK005 Is it clear which of the two percentiles is recorded? [Ambiguity, Spec §Clarifications]
- [X] CHK006 Is "the motif is in the song" defined independently of the check under test? [Clarity, Spec §FR-003, Research §R4]

## Scenario and Edge Case Coverage

- [X] CHK007 Are the cases of no palette and no motif covered? [Edge Case, Spec §Edge Cases]
- [X] CHK008 Is the empty percentile's meaning kept for fewer than two songs and for older records? [Edge Case, Spec §Assumptions]
- [X] CHK009 Is repeatability stated as a measurable result? [Measurability, Spec §SC-003]

## Notes

- CHK001, CHK006: the review showed that one use in four songs may be within chance. The good plan now has the motif in each song (spec and research changed).
- CHK008: an empty percentile stays valid for older records and for fewer than two songs.
