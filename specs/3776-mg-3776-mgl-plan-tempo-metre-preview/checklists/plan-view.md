# Plan View Requirements Quality Checklist: MG-3776

**Purpose**: Unit tests for the requirements of the plan card's tempo labels and metre conflicts
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality met; it does not mean the work is done. `/speckit-implement`
reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 - Are all three tempo change kinds (reset, override, unchanged) defined? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the content of a metre conflict entry (section, track, theme, both metres) fully listed? [Completeness, Spec §FR-003]
- [x] CHK003 - Is every place the plan card appears (accepted plan, preview, AI plan at plan review) named? [Completeness, Spec §FR-005]
- [x] CHK004 - Does the spec say what the card says generation will do with a conflict? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK005 - Is "the song tempo" defined unambiguously? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is equality of two tempos defined (precision)? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is a metre conflict defined by one stated rule rather than by example only? [Clarity, Spec §Clarifications]
- [x] CHK008 - Are the exact words of the reset and override labels given? [Clarity, Spec §FR-002, contracts/plan-card-lines.md]

## Requirement Consistency

- [x] CHK009 - Is the conflict rule consistent with what generation does, so the card never names a place generation does not regroup? [Consistency, Spec §FR-003]
- [x] CHK010 - Do the requirements keep the MGL text and other card lines unchanged, consistent with "description only"? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [x] CHK011 - Does each acceptance criterion name a test and its failure condition? [Measurability, Spec §SC-003]
- [x] CHK012 - Is "before generation starts" made checkable (no generated notes at the time the card is read)? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are negative cases defined (theme in matching sections, theme without METER, single tempo)? [Coverage, Spec §US1-2]
- [x] CHK014 - Are mid-section metre changes, muted cells, engine tracks, FROM-derived themes and invalid plans addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is the ordering and de-duplication of several conflicts specified? [Coverage, Spec §FR-004]

## Non-Functional

- [x] CHK016 - Is accessibility specified (labels in words, not colour or symbols)? [Accessibility, Spec §Clarifications]
- [x] CHK017 - Is the no-provider-contact and no-generation constraint stated? [Privacy, Spec §FR-005]

## Notes

- Reviewed by the feature agent before analyze; items are ticked only when the spec, plan or contract meets them.
