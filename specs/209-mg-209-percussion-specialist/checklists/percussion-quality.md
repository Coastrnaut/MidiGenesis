# Percussion Specialist Requirements Quality Checklist: MG-209

**Purpose**: Reviewer-owned unit tests for the MG-209 requirements (playable GM mapping and timing, genre sensitivity, density control, fills, locks, offline default, provenance, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the implementation is complete. Generated unchecked; `/speckit-implement` reads but never toggles these markers.

## Requirement Completeness

- [ ] CHK001 - Are all playability checks (channel, key range, timing, duplicates, limbs, hi-hat) enumerated with their finding codes? [Completeness, Spec §FR-001, Data model]
- [ ] CHK002 - Is the drum-track resolution rule (role or channel 10) specified? [Completeness, Clarifications]
- [ ] CHK003 - Is the behaviour for genres without drums defined? [Completeness, Spec §FR-002, §US2]
- [ ] CHK004 - Is the fill rule (density factor 1.5, toms) stated for the section's last bar? [Completeness, Clarifications]

## Requirement Clarity

- [ ] CHK005 - Is the timing tolerance quantified (PPQ/24 from the sixteenth or sixteenth-triplet grid)? [Clarity, Clarifications]
- [ ] CHK006 - Are hands and feet defined by key, and are the limits stated? [Clarity, Clarifications]
- [ ] CHK007 - Is "density" defined as hits per bar with inclusive bounds and 0 = unbounded? [Clarity, Clarifications]
- [ ] CHK008 - Is the ranking formula unambiguous, including the target when the range is unbounded? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK009 - Is the candidate filter (zero playability findings) consistent with the review codes in FR-001? [Consistency, Spec §FR-001, §FR-003]
- [ ] CHK010 - Is the GM key range consistent with the project's existing kit map and the S086 limitation? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK011 - Can SC-003 (genre ordering) be verified independently from the genre profile catalog? [Measurability, Spec §SC-003]
- [ ] CHK012 - Can SC-001 be verified by recomputation from note lists, independently of the specialist's checker? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are refusal codes defined for every invalid input including min > max? [Coverage, Spec §Edge Cases]
- [ ] CHK014 - Is the infeasible outcome defined for an impossible density range? [Edge Case, Spec §US2]
- [ ] CHK015 - Are empty drum tracks covered? [Edge Case, Spec §Edge Cases]

## Non-Functional, Dependencies and Provenance

- [ ] CHK016 - Are attempt and findings bounds quantified? [Non-Functional, Spec §FR-003]
- [ ] CHK017 - Is provider use limited to the MG-203 policy? [Security, Spec §FR-006]
- [ ] CHK018 - Is the playability model stated as a rule of thumb, and the GM map limitation recorded without a verification claim? [Provenance, Spec §Assumptions]
- [ ] CHK019 - Is regression evidence (Debug, Release, core-only) required? [Coverage, Spec §SC-004]

## Notes

- Generated for the lead reviewer; items stay unchecked until reviewed.
