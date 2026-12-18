# Claim Honesty Checklist: A fair-pair setting that really listens to the other tracks

**Purpose**: Review whether the requirements make each label's claim precise, measurable and fair, and keep everything else unchanged
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 - Is "fits the other tracks" defined by a measurable rule (which distances, which tracks, which time overlap)? [Completeness, Spec §Clarifications, §Key Entities]
- [ ] CHK002 - Is "the song's motif" defined, including where it comes from and what is repeated (rhythm, steps)? [Completeness, Spec §FR-005]
- [ ] CHK003 - Is it stated where the motif is placed (section starts, or every four bars without sections) and how its span is cut? [Completeness, Spec §FR-004, §Edge Cases]
- [ ] CHK004 - Are the refusals listed with their reasons and what to do? [Completeness, Spec §FR-006, data-model.md]

## Requirement Clarity

- [ ] CHK005 - Is the move rule for a clashing note precise (nearest, tie lower, at most 6, inside the range, else left out)? [Clarity, Spec §FR-003]
- [ ] CHK006 - Is the motif's shift search order and limit stated? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Are the sides of each new pair named? [Clarity, Spec §FR-007, contracts/listening-settings.md]

## Requirement Consistency

- [ ] CHK008 - Do the motif and the listening rule agree (a placed motif never clashes)? [Consistency, Spec §FR-004]
- [ ] CHK009 - Are the new record labels distinct from the old labels that mean "joins the bars around it"? [Consistency, research.md]
- [ ] CHK010 - Do the verdict rules for old and new settings agree with MG-1384 (one setting differs)? [Consistency, Spec §FR-007, data-model.md]

## Acceptance Criteria Quality

- [ ] CHK011 - Does each label have one case that fails before (side A or the old setting) and passes after (side B)? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK012 - Is "unchanged" for the old settings measured by the existing checks? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are drum tracks, muted tracks and songs where only the made track plays covered? [Coverage, Spec §Edge Cases, §FR-006]
- [ ] CHK014 - Is a section start where no shift fits covered, and is the count shown? [Edge Case, Spec §User Story 2]

## Guard Rail and Honesty

- [ ] CHK015 - Is it stated that the options are off for every other caller, so generation, charts and delivered songs are unchanged? [Guard rail, Spec §Assumptions, research.md]
- [ ] CHK016 - Is it stated that the claim is limited to semitone clashes and no wider style claim is made? [Honesty, Spec §Assumptions]
- [ ] CHK017 - Is the offline, no-provider nature stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state; it does not change the markers.
