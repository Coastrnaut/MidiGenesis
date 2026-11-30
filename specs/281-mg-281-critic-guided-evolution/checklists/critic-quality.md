# Critic-Guided Evolution Requirements Quality Checklist: MG-281 Critic-guided evolution

**Purpose**: Reviewer-owned "unit tests for the requirements" of critic-guided evolution (critique schema, localized operators, equal-budget ablation, provider separation, locks, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the implementation is complete. Generated unchecked; depth Standard; audience: lead reviewer (PR).

## Requirement Completeness

- [x] CHK001 - Are every critique field, its type, range and size limit specified? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the mapping from each critique area to mutation families fully specified, including non-pitched tracks? [Completeness, Spec §Clarifications, §FR-003]
- [x] CHK003 - Are all rejection reasons for unusable findings enumerated? [Completeness, Spec §FR-003]
- [x] CHK004 - Are the contents of the ablation report (per seed and summary) fully listed? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 - Is the budget unit ("proposal") defined so that equal budgets are unambiguous, including refused proposals? [Clarity, Spec §Clarifications]
- [x] CHK006 - Are win, tie and loss defined with a numeric tolerance? [Clarity, Spec §FR-007]
- [x] CHK007 - Is the acceptance rule for a proposal stated with its threshold? [Clarity, Spec §FR-005]
- [x] CHK008 - Is the offline critic's derivation (which slices become findings, how severity is set) stated precisely? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK009 - Do both arms share start piece, fitness, seed and acceptance rule in every requirement that mentions them? [Consistency, Spec §FR-005, §FR-006]
- [x] CHK010 - Is bar numbering consistent between critique findings and the mutation catalog's targets? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK011 - Can "equal budgets" be objectively verified from the report alone? [Measurability, Spec §SC-001]
- [x] CHK012 - Is the fixture for "guided beats random" defined so the expected outcome follows from its construction, not from tuning? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are no-usable-finding, all-refused, overlapping findings, track -1 and cancellation cases specified? [Coverage, Spec §Edge Cases]
- [x] CHK014 - Are malformed critique inputs (missing fields, out-of-range severity, too many findings, unknown source) covered? [Coverage, Spec §US1]

## Non-Functional, Honesty and Provenance

- [x] CHK015 - Is it explicit that the fitness is a metric/critic score and not musical quality, in requirements and report? [Honesty, Spec §FR-007, §Non-Goals]
- [x] CHK016 - Are real provider results required to be reported separately, with mocks labelled as protocol tests and "not run" stated otherwise? [Provenance, Spec §FR-008]
- [x] CHK017 - Is the offline, network-free and Qt-free nature of the core code stated, with no provider call in this feature? [Constraint, Spec §FR-011, §Non-Goals]
- [x] CHK018 - Are lock invariants (notes, chords, tracks, sections) required for every returned piece? [Locks, Spec §FR-009]
- [x] CHK019 - Are register sources cited for the design and no new unverified sources introduced? [Provenance, Plan §research]

## Dependencies and Regression

- [x] CHK020 - Are dependencies on MG-277 and MG-272 and the "unchanged behaviour" of evolution, mutation and refinement stated? [Dependency, Spec §Assumptions, §FR-011]
- [x] CHK021 - Is the evidence for native gates (red log, feature-check log) specified? [Traceability, Plan §Constitution Check]

## Notes

- Reviewer-owned; `/speckit-implement` reads but never toggles these markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked equal budgets per seed in the critic-guided ablation (the weak result is reported honestly; fitness is not musical quality), hash-chained lineage with byte-identical resume and cancel in staged campaigns, preference fits labelled synthetic unless user comparisons exist with a sufficiency rating, and the blind-listening tooling that never creates participants or ratings, keeps synthetic data ineligible, seals the key and leaves the frozen preregistration and held-out prompts untouched.
