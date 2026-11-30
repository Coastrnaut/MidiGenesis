# Rhythm Specialist Requirements Quality Checklist: MG-207

**Purpose**: Reviewer-owned unit tests for the MG-207 requirements (meter-aware grid, distinct candidates, locks, offline default, provenance, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the implementation is complete. Generated unchecked; `/speckit-implement` reads but never toggles these markers.

## Requirement Completeness

- [x] CHK001 - Are metrical weights defined for every supported meter family (simple, compound, odd eighths, x/2, x/16)? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 - Is the behaviour across meter changes within a piece specified? [Completeness, Spec §US1]
- [x] CHK003 - Are all profile fields (onsets, density, syncopation, accent alignment, off-grid) defined with formulas? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK004 - Is the source of candidate strategies (category, role compatibility, explicit list) fully specified? [Completeness, Spec §FR-004, Clarifications]

## Requirement Clarity

- [x] CHK005 - Is "onset" defined unambiguously for chords and simultaneous drum hits? [Clarity, Clarifications]
- [x] CHK006 - Is "distinct" quantified (distance measure, threshold, comparison set)? [Clarity, Spec §US3]
- [x] CHK007 - Are finding thresholds (accent difference 10, density factor 2, unison of at least two bars) stated? [Clarity, Clarifications]
- [x] CHK008 - Is the candidate ranking formula, including the no-partner case, unambiguous? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK009 - Is the "middle of the bar" rule in US1 consistent with the weight definition in Clarifications (even number of at least four groups)? [Consistency]
- [x] CHK010 - Do lock refusals (track, section) and lock preservation (notes) agree with MGL and the MG-202 invariant? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK011 - Can SC-001 be measured from hand-written tables independent of the implementation? [Measurability, Spec §SC-001]
- [x] CHK012 - Is SC-002 stated for every meter fixture and for every candidate pair? [Measurability, Spec §SC-002]
- [x] CHK013 - Is the >= 95% on-grid requirement for candidates justified given triplet-capable strategies? [Measurability, Spec §US3]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are refusal codes defined for unknown track/section, non-playing track, bad counts, incompatible strategy and unknown partner? [Coverage, Spec §Edge Cases]
- [x] CHK015 - Is the infeasible case (no distinct candidate within the attempt bound) defined? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Are empty tracks and empty bars handled without division by zero? [Edge Case, Spec §Edge Cases]

## Non-Functional, Dependencies and Provenance

- [x] CHK017 - Are the attempt bound (4 x candidates) and the findings cap (500) stated? [Non-Functional, Spec §FR-003, §FR-004]
- [x] CHK018 - Is determinism per seed required for candidates? [Non-Functional, Spec §US3]
- [x] CHK019 - Is provider use limited to the MG-203 policy and is mock labelling required? [Security, Spec §FR-007]
- [x] CHK020 - Are sources limited to the register, with no perceptual claims and no named groove templates? [Provenance, Spec §Assumptions]
- [x] CHK021 - Is regression evidence (Debug, Release, core-only) required? [Coverage, Spec §SC-004]

## Notes

- Generated for the lead reviewer; items stay unchecked until reviewed.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked findings linked to bars and tracks, dry runs of every candidate on a private copy plus the MG-202 lock invariant (approved result equals the dry run), lock-kept bars and refused locked tracks/sections, meter weight tables checked by hand for 4/4, 3/4, 6/8, 7/8 and 12/8, the documented decision that collisions on user-locked bass notes are reported but never disqualify, and the playability rule that drops drums_four_on_floor; offline and deterministic with labelled mock provenance.
