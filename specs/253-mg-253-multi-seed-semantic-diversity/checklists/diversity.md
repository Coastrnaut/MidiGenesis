# Semantic Diversity Requirements Quality Checklist: MG-253 Multi-seed semantic diversity

**Purpose**: Reviewer-owned "unit tests for the requirements" of seed diversity, near-duplicate detection, coverage matrix, alias audit and instability handling
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. Generated unchecked; `/speckit-implement` reads but never changes these markers.

## Requirement Completeness

- [ ] CHK001 - Are all descriptor features enumerated with their quantisation (classes, caps, units)? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are the three seed policies defined with an acceptance rule each and a reason requirement for the non-default ones? [Completeness, Spec §FR-002, §FR-003]
- [ ] CHK003 - Are the five coverage contexts specified precisely enough (key, metre, register, harmony) to be reproduced? [Completeness, Spec §US3]
- [ ] CHK004 - Is the content of the generated report (thresholds, exemptions, closest pairs, matrix, alias audit, history) specified? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK005 - Is "semantically distinct" defined by a measurable rule rather than adjectives? [Clarity, Spec §US1-AC1]
- [ ] CHK006 - Is the seed-set distance between two strategies defined unambiguously (direction, aggregation)? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is "unstable strategy" distinguished clearly from a typed refusal in an unsuitable context? [Clarity, Spec §Assumptions, §FR-005]
- [ ] CHK008 - Is "limited" seed policy defined so that it cannot become a blanket escape from the open-policy rule? [Ambiguity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK009 - Are thresholds identical across spec, clarifications, plan and contracts (0.10 / 4 / 0.25 / 0.20, 8 seeds)? [Consistency]
- [ ] CHK010 - Does the "independent" rule (exact fingerprint equality) agree with the descriptor-based rules without contradiction? [Consistency, Spec §FR-003]
- [ ] CHK011 - Is the MG-252 "no strategy change / fixtures unchanged" constraint consistent with declaring policies in metadata? [Consistency, Spec §FR-009]

## Acceptance Criteria Quality

- [ ] CHK012 - Is the process for choosing thresholds after a measurement spike documented honestly, with the observed values reported? [Measurability, Spec §Clarifications]
- [ ] CHK013 - Are planted defects for every enforced rule listed so that each failure mode is demonstrable? [Measurability, Spec §FR-008]
- [ ] CHK014 - Are run-time bounds stated per build configuration? [Measurability, Spec §SC-005]

## Scenario & Edge Case Coverage

- [ ] CHK015 - Are short outputs (fewer than 3 onsets), empty outputs and drum-only material addressed by the descriptor requirements? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 - Is the expected treatment specified for strategies whose differences are only expressive (timing, accents)? [Coverage, Spec §Edge Cases]
- [ ] CHK017 - Is behaviour specified if an exact alias exists only in a non-fixture context? [Coverage, Spec §FR-006]

## Non-Functional, Dependencies & Regression

- [ ] CHK018 - Is it explicit that results are structural similarity measurements and never perceptual or quality claims? [Assumption, Spec §Assumptions; S063]
- [ ] CHK019 - Are the cited sources (S032, S063) and the MG-270 lineage recorded, with no new sources required? [Traceability, research.md]
- [ ] CHK020 - Are offline/Qt-free/every-preset requirements stated? [Non-Functional, Spec §FR-009]
- [ ] CHK021 - Is the open item that MCP `generator.describe` does not expose the seed policy recorded? [Gap, Plan §Technical Context]
- [ ] CHK022 - Are lock invariants confirmed out of scope (measurement only, no score mutation)? [Coverage, Gap]

## Notes

- Lead review pending. The agent does not tick these items.
