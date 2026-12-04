# Statistics Requirements Quality Checklist: Round 6 power recheck (RP-175)

**Purpose**: Unit tests for the recheck requirements: statistical correctness and completeness
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Is the set of entries in scope defined by weight and countable (18 contrast, 3 reanalysis)? [Completeness, Spec §FR-001, §SC-001]
- [x] CHK002 - Are the fields to extract per entry (n, test, alpha, sidedness, effect, source) enumerated? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the treatment of reanalysis entries (no test, consistency check only) stated? [Completeness, Spec §Edge Cases]
- [x] CHK004 - Is the E63 check specified with its n, margin, true difference and SD grid? [Completeness, Spec §FR-007, Clarifications]
- [x] CHK005 - Is a fix required for every flag, at generator level? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK006 - Is "plausible effect" defined so that underpowered can be decided objectively? [Clarity, Spec §FR-005, Clarifications]
- [x] CHK007 - Is "trivial" defined, including a primary the manipulation cannot move? [Clarity, Spec §FR-005]
- [x] CHK008 - Is "Holm worst case" defined for both family and round level, with m_round stated? [Clarity, Spec §FR-004, §Assumptions]
- [x] CHK009 - Is the simulation model for rank tests (distribution, replicates, seed) stated? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK010 - Do the flag definitions in FR-005 and the edge cases agree (trivial entries get no power figure, undefined tests are inconsistent)? [Consistency, Spec §FR-005, §Edge Cases]
- [x] CHK011 - Is the 500-word limit consistent between SC-004 and the clarifications? [Consistency, Spec §SC-004]
- [x] CHK012 - Is m_round consistent with the conventions of experiments-r6.md (registered primaries with a claim family)? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK013 - Is determinism (identical repeated output) measurable? [Measurability, Spec §SC-003]
- [x] CHK014 - Is coverage measurable from the experiments index? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are entries without an effect source covered (MDE instead of power)? [Coverage, Spec §Edge Cases]
- [x] CHK016 - Is the round-level implication requirement (realistic pass count via step-down) specified? [Coverage, Spec §FR-008]

## Non-Functional, Dependencies and Assumptions

- [x] CHK017 - Are offline, stdlib, `python -I`, no-credential and no-other-file-edit constraints stated? [Non-Functional, Spec §FR-009, §FR-010]
- [x] CHK018 - Are effect sources named as files in docs/lab/paper? [Dependency, Spec §Assumptions]
