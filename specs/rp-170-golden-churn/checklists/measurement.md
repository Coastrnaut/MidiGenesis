# Measurement Validity Checklist: RP-170 Golden and fixture churn study

**Purpose**: Unit tests for the requirements of the churn study (measurement validity and report completeness)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Is the commit window defined with an exact bound and a stated count? [Completeness, Spec §FR-001]
- [x] CHK002 - Is every fixture class enumerated with a matchable pattern? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the set of re-pin message phrases listed explicitly? [Completeness, Spec §FR-004]
- [x] CHK004 - Is the time-cost estimate required to state its formula and per-event assumptions? [Completeness, Spec §FR-010]
- [x] CHK005 - Is a named keep-exact list of paper-relied determinism tests required? [Completeness, Spec §FR-012]

## Requirement Clarity

- [x] CHK006 - Is "re-pin event" defined so that creations, deletions and renames are excluded? [Clarity, Spec §Key Entities]
- [x] CHK007 - Is "hash-only test diff" defined with a minimum hex length? [Clarity, Spec §Assumptions]
- [x] CHK008 - Is "feature branch" defined in terms of merge parents? [Clarity, Spec §Key Entities]
- [x] CHK009 - Is "failed gate" defined by a concrete message rule and look-back distance? [Clarity, Spec §FR-008]
- [x] CHK010 - Are the assertion kinds (exact byte hash, tolerance, property) mutually exclusive and each test assigned exactly one? [Clarity, Spec §US3]

## Requirement Consistency

- [x] CHK011 - Do the window definitions in FR-001 and the Clarifications (Rounds 3-5 subset for headlines) agree? [Consistency, Spec §FR-001]
- [x] CHK012 - Is the top-N for churners consistent between FR-003 (15), US3 (10 owning tests) and SC-003? [Consistency]
- [x] CHK013 - Are merge commits excluded consistently from re-pin counting and included only for branch detection? [Consistency, Spec §Edge Cases, §FR-007]

## Acceptance Criteria Quality

- [x] CHK014 - Is each proposal required to cite a measured number and have at least two checkable acceptance criteria? [Measurability, Spec §FR-011]
- [x] CHK015 - Is determinism of the measuring output objectively checkable (byte-identical reruns)? [Measurability, Spec §FR-014]
- [x] CHK016 - Is a manual spot-check procedure with a sample size defined? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK017 - Are commits with no MG id handled for round labelling? [Edge Case, Spec §Edge Cases]
- [x] CHK018 - Is the undercount risk of message-only failed-gate detection stated as a limitation? [Assumption, Spec §Assumptions]
- [x] CHK019 - Is trigger attribution defined for separate re-pin commits outside any feature branch? [Coverage, Plan research R5]

## Non-Functional, Privacy and Boundaries

- [x] CHK020 - Are the no-network, no-provider and no-product-change boundaries stated? [Non-Functional, Spec §FR-013]
- [x] CHK021 - Are the allowed output locations listed so nothing else is written? [Scope, Spec §Input, Plan]
- [x] CHK022 - Is it stated that proposals are backlog for engineering and create no MG ids? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
