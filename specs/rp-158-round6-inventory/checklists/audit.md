# Audit Requirements Quality Checklist: RP-158 Round 6 inventory

**Purpose**: Unit tests for the requirements of a research audit document (completeness, traceability, honesty)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the inventory
is written. `/speckit-implement` reads this state but does not change markers.

## Requirement Completeness

- [x] CHK001 - Is the full set of inputs per claim (revised claim, reason texts, notes, nodes, experiments, deviations, scope, preregistration, reviews, red teams) enumerated? [Completeness, Spec §FR-002, Input]
- [x] CHK002 - Are all six row fields (paper, code, gap, unmeasured, type, Round 5) required for every row? [Completeness, Spec §FR-002]
- [x] CHK003 - Are claim-level gaps (not tied to one reason) required in addition to reason rows? [Completeness, Spec §FR-001]
- [x] CHK004 - Is the roll-up (per-pillar counts, cross-cutting gaps, candidate work) required? [Completeness, Spec §FR-004..FR-006]
- [x] CHK005 - Is the pinned revision for citations a stated requirement? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK006 - Are the five gap types defined unambiguously, including the library-only reachability case? [Clarity, Spec §FR-002, Clarifications]
- [x] CHK007 - Is "latest review" defined precisely enough to select files? [Clarity, Spec §Assumptions]
- [x] CHK008 - Are "full" and "partial" Round 5 coverage defined? [Clarity, Spec §Clarifications]
- [x] CHK009 - Is the set of reviewer findings that must appear in rows defined (SC-005)? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK010 - Do FR-002 gap types and the contract's allowed type values match? [Consistency, Spec §FR-002, contracts/inventory-format.md]
- [x] CHK011 - Do the spot-check counts agree between FR-010 and SC-003 (>=20, all claims)? [Consistency]
- [x] CHK012 - Does the pinned revision in the plan research (D1) match the spec assumption? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK013 - Is each success criterion countable without judgement (80 rows, 0 empty cells, recount equality, 0 mismatches)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK014 - Does each user story have an independent test and Given/When/Then scenarios? [Acceptance Criteria, Spec §User Stories]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are blocked or conceded reasons (e.g. C04-R4) addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Is the case of a citation moving on main after the pin addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Is the case "capability exists but never measured" addressed? [Edge Case, Spec §Edge Cases]

## Honesty and Research Boundaries (non-functional)

- [x] CHK018 - Is the prohibition on quality, listening and participant claims stated? [Spec §FR-007]
- [x] CHK019 - Is the no-product-change / no-build / no-provider-call boundary stated and verifiable? [Spec §FR-008, quickstart step 4]
- [x] CHK020 - Are candidate Round 6 items required to state a falsifying result, and labelled ideas not commitments? [Spec §FR-006]
- [x] CHK021 - Is pending Round 5 work prevented from being credited as done? [Spec §Assumptions, plan research D4]

## Dependencies and Assumptions

- [x] CHK022 - Is the source of Round 5 status (engineering ledger on origin/main, date) documented? [Assumption, Spec §Assumptions]
- [x] CHK023 - Is the dependency on helper drafts and lead verification (assembly, de-duplication, spot-check) documented? [Dependency, Spec §Assumptions, plan §Summary]

## Notes

- Evaluated by the feature agent before /speckit-analyze per the project rule (lesson 2026-12-03).
