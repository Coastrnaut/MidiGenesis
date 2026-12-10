# Parameterization and Isolation Requirements Checklist (MG-1034)

**Purpose**: Requirements-quality review of family declarations, counts, per-case temp isolation and crash containment
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 - Are the converted families and their cases listed exactly (names and count)? [Completeness, Spec §FR-007, data-model]
- [ ] CHK002 - Is the content of the family list (columns, when it is written) specified? [Completeness, Spec §Clarifications Q1, Key Entities]
- [ ] CHK003 - Are the temporary-folder variables for all three platforms named? [Completeness, Spec §Clarifications Q2, FR-004]
- [ ] CHK004 - Is the reset's scope limit (only below the build's test-temp folder) required? [Completeness, Spec §FR-005]
- [ ] CHK005 - Are the evidence items (properties before/after, fault log, per-case output) named? [Completeness, plan step 4]

## Requirement Clarity

- [ ] CHK006 - Are the allowed property changes of a converted case enumerated, with everything else required equal? [Clarity, Spec §FR-002]
- [ ] CHK007 - Is "crash" defined concretely for the self-test? [Clarity, Spec §Clarifications Q4]
- [ ] CHK008 - Is "shared state leak" made measurable (another case's files unchanged, leftovers counted)? [Clarity, Spec §US2 scenario 3]

## Requirement Consistency

- [ ] CHK009 - Is the case count (17) consistent between assumptions, data model and plan? [Consistency]
- [ ] CHK010 - Does keeping existing ENVIRONMENT entries agree between the edge cases, clarification Q2 and the contract? [Consistency]
- [ ] CHK011 - Are the new test names (reset and the two checks) consistent across spec, plan and contract? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK012 - Do SC-001..SC-004 each have a countable target? [Measurability, Spec §SC]
- [ ] CHK013 - Does each user story have Given/When/Then scenarios and an independent test? [Acceptance Criteria, Spec §US1-2]

## Scenario and Edge Case Coverage

- [ ] CHK014 - Are missing, extra and renamed cases all covered by the family check requirement? [Coverage, Spec §FR-003]
- [ ] CHK015 - Is the single-case run (one case selected) covered for the reset? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 - Is a preset where a family is not built (core-only) addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 - Is a planted failing case required to fail alone (others in its family still pass)? [Coverage, Spec §US1 scenario 3, SC-003]

## Safety and Dependencies

- [ ] CHK018 - Is MG-1033 named as predecessor and the multikey file's moved location used? [Dependency, Spec §Input, plan structure]
- [ ] CHK019 - Are product, history, pinned and out/ files excluded from change? [Safety, Spec §FR-008]
- [ ] CHK020 - Is a crash required never to be reported as a pass? [Safety, Spec §FR-006, SC-004]

## Notes

- Evaluated against spec.md, plan.md, research.md, data-model.md and contracts/checks.md before analyze.
