# Experiment Requirements Quality Checklist: E02 plan ablation suite

**Purpose**: Unit tests for the E02 requirements (merge gate depth) before analyze and implement
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it never means implementation is
done. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 - Are all four ablation rewrites (flat, THEME, REGISTER, looped) defined precisely enough to be applied mechanically to any plan? [Completeness, Spec §FR-002]
- [x] CHK002 - Are every segmentation parameter and feature named with a value, so the measure is fixed before the run? [Completeness, Spec §FR-003]
- [x] CHK003 - Is each result key the runner validates (primary p, secondaries with ids, mde) specified? [Completeness, Spec §FR-004, §FR-005]
- [x] CHK004 - Are the evidence files and their contents named? [Completeness, Spec §FR-009]
- [x] CHK005 - Are the manipulation checks named per element with the field each one reads? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK006 - Is "share of the brief's section targets met" defined with its two targets and how brief section names are compared? [Clarity, Spec §FR-004]
- [x] CHK007 - Is "families the element does not control" defined per element? [Clarity, Spec §FR-005, Clarifications]
- [x] CHK008 - Is the MDE's unit, power and alpha stated? [Clarity, Spec §FR-004, Clarifications]
- [x] CHK009 - Is "separation AUC" defined (direction folded) and its threshold stated? [Clarity, Spec §FR-007]
- [x] CHK010 - Is the S1/S2 unit (prompt, plans containing the element) defined? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK011 - Do the outcome rules agree with the entry's support predicate and the rule that the result holds raw p only? [Consistency, Spec §FR-008]
- [x] CHK012 - Are the strata kept separate everywhere (never pooled; Claude and Qwen apart)? [Consistency, Spec §FR-006]
- [x] CHK013 - Do the Edge Cases and FR-004 agree on what happens when pairs are lost to crashes? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK014 - Does each user story have Given/When/Then scenarios that a simulated studio can plant? [Measurability, Spec §User Stories]
- [x] CHK015 - Are the success criteria countable without reading the analysis code? [Measurability, Spec §SC-001..004]

## Scenario and Edge Case Coverage

- [x] CHK016 - Are not-ablatable and uncompilable plans covered, including how they enter the pairs? [Coverage, Spec §FR-002, §Edge Cases]
- [x] CHK017 - Is the runner's fallback (method refused) covered for the primary? [Coverage, Spec §FR-004, US1-4]
- [x] CHK018 - Is the absent-sources case for S1/S2 covered without stopping S3? [Coverage, Spec §US3-1]

## Non-Functional, Dependencies and Assumptions

- [x] CHK019 - Are offline, zero-spend, no-credential and no-home-path rules stated? [Non-Functional, Spec §FR-009]
- [x] CHK020 - Are the divergences from the entry text (segmentation file, reproduce vs snapshot, metrics vs analyze, MG-721 helpers) recorded as method notes or divergence notes? [Assumption, Spec §Assumptions, §Divergence note]

## Notes

- Items are evaluated by the feature agent right after generation (CLAUDE.md lesson 2026-12-03) and the spec is fixed
  for any item not met.
- Review 2026-12-06: 20/20 met after fixes: CHK001 (flat energy rule and looped repeat count stated), CHK003
  (secondary ids E02.theme and E02.register), CHK006 (case-insensitive name comparison), CHK011 (the outcome follows
  the primary; off-target changes outside the margin listed as effects, matching the entry's contrary text).
