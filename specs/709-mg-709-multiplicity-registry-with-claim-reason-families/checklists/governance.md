# Governance Requirements Checklist: Multiplicity registry (MG-709)

**Purpose**: Requirements-quality review of the registry, freeze refusals, result refusals and family adjustment before tasks
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text adequate, not that it is implemented.

## Requirement Completeness

- [ ] CHK001 - Are the registry's family kinds, keys and member rules fully specified? [Completeness, Spec §FR-001-FR-004, Data model]
- [ ] CHK002 - Is every freeze-time refusal listed with its exit code? [Completeness, Spec §FR-006]
- [ ] CHK003 - Is every result-time refusal listed with its outcome and exit code? [Completeness, Spec §FR-007]
- [ ] CHK004 - Is the deviation record (fields, who writes it, when it validates) specified? [Completeness, Spec §FR-005]
- [ ] CHK005 - Are the adjustment levels (alpha, q) fixed in the requirements rather than left to R6-090? [Completeness, Clarifications]

## Requirement Clarity

- [ ] CHK006 - Is "a p-valued key" defined precisely? [Clarity, Clarifications]
- [ ] CHK007 - Is "a support predicate naming more than one p-value" defined with countable terms? [Clarity, Spec §FR-006]
- [ ] CHK008 - Is the meaning of "not run" members (p = 1, listed) stated? [Clarity, US3]
- [ ] CHK009 - Is "claim-reason id" given as a pattern? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK010 - Are the runner's no-statistics rule and the result checks consistent (where the checks live)? [Consistency, Spec §FR-009, Clarifications]
- [ ] CHK011 - Is the add-only freeze consistent with registry rewrites for new entries? [Consistency, Clarifications, Edge Cases]
- [ ] CHK012 - Is the existing primary-only adjusted-key refusal widened consistently to the whole result? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [ ] CHK013 - Do Holm and BH acceptance values cite published sources with locators? [Traceability, US3, research.md]
- [ ] CHK014 - Are planted cases counted (n of n) in success criteria? [Measurability, SC-003]
- [ ] CHK015 - Is the evidence file of the tests named? [Traceability, SC-005]

## Scenario and Edge Case Coverage

- [ ] CHK016 - Are null p, empty exploratory families and two-entry reasons covered? [Edge Case]
- [ ] CHK017 - Is the effect on planted runner fixtures (they must keep freezing) addressed? [Dependency, Plan]

## Non-Functional

- [ ] CHK018 - Are offline and zero-spend constraints stated? [Clarifications]
- [ ] CHK019 - Is the one-implementation rule for Holm and BH checkable? [Spec §FR-008]
