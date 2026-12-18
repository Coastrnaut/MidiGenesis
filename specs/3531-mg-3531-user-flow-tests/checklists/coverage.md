# Requirements Quality Checklist: MG-3531 test-only slice

**Purpose**: Review the quality of the requirements for the flow table, the propose fuzz, the two flow tests and the guide sections
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it says nothing about implementation.

## Requirement Completeness

- [ ] CHK001 Are all 19 audit flows named with a state, and is every open flow given a reason and a follow-up? [Completeness, Spec §Scope, FR-001, FR-008]
- [ ] CHK002 Are the refusal rules of the table check listed completely (fields, ids, state, tests, note)? [Completeness, Spec §FR-002]
- [ ] CHK003 Does each new test have exactly one named planted fault, and is the expected result under it stated? [Completeness, Spec §FR-004, FR-005, FR-006, AC-2]
- [ ] CHK004 Is the content of each new guide section defined (what the person sees, why, music lost or not, what to do)? [Completeness, Spec §FR-007]
- [ ] CHK005 Is the handling of a flow found broken stated (reported, left open, not fixed)? [Completeness, Spec §FR-010]

## Requirement Clarity

- [ ] CHK006 Is "the song's current version is unchanged" defined in checkable terms? [Clarity, Spec §FR-003, data-model]
- [ ] CHK007 Are the fuzz seed, case count and case classes fixed? [Clarity, Spec §Clarifications, FR-003, SC-002]
- [ ] CHK008 Is "the workspace is released" defined by observable evidence rather than by timing? [Clarity, Spec §Clarifications, FR-006]
- [ ] CHK009 Is "covered" defined (the test drives the whole flow through the person's entry point)? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [ ] CHK010 Do the covered and open counts in SC-004 agree with the re-map table? [Consistency, Spec §Scope, SC-004]
- [ ] CHK011 Do the planned test names in plan.md match those in the spec and quickstart? [Consistency, plan §Project Structure]
- [ ] CHK012 Is the MG-3532 coordination consistent (only rows S-18 and C-06 change; S-19 stays open)? [Consistency, Spec §Scope, FR-007]

## Acceptance Criteria Quality

- [ ] CHK013 Is every success criterion countable (rows, cases, tests, planted faults, files)? [Measurability, Spec §SC-001..SC-005]
- [ ] CHK014 Does each ledger acceptance item (AC-1, AC-2, AC-3) map to at least one FR and one SC? [Traceability, Spec §Input]

## Scenario and Edge Case Coverage

- [ ] CHK015 Are refused proposals, accepted proposals and over-limit proposals each covered by a requirement? [Coverage, Spec §US2, Edge Cases]
- [ ] CHK016 Is the core-only build case (studio program absent) addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 Is the known product gap W7-57 handled without a test that passes on broken behaviour? [Edge Case, Spec §Edge Cases, R2]
- [ ] CHK018 Is platform dependence of covering tests addressed (registered in the configured build)? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK019 Are run-time bounds stated for the new tests? [Non-functional, plan §Technical Context]
- [ ] CHK020 Is determinism of the fuzz across machines required? [Non-functional, Spec §Edge Cases]
- [ ] CHK021 Are the no-provider, dev-fixtures-only and no-product-change rules stated? [Constraint, Spec §FR-009, SC-005]

## Dependencies and Assumptions

- [ ] CHK022 Is the dependency on MG-3532's table (local proto branch) and the audit source recorded? [Assumption, Spec §Assumptions]

## Notes

- Items are reviewed by the feature agent before analyze; `/speckit-implement` reads checklist state but does not change markers.
