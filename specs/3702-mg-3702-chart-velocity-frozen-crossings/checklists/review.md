# Acceptance-Rule Review Checklist: MG-3702 official CHART reading

**Purpose**: Unit tests for the requirements of the official CHART reading (formula, O, labels, unchanged outputs, privacy, tests)
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied, not that the code is done.

## Requirement Completeness

- [x] CHK001 Is the single held term named exactly, with every other term stated as unchanged? [Completeness, Spec §FR-001]
- [x] CHK002 Is the formula given with its scale (0..1 and points), the source of w and the one-sided min? [Completeness, Spec §FR-002]
- [x] CHK003 Is O defined as the title's registered parent O (parents.json, v2), never the immediate parent, scored in the same invocation with the same binary and switches, with no cache? [Completeness, Spec §FR-003]
- [x] CHK004 Is the scorer sha256 printed beside the reading required? [Completeness, Spec §FR-003]
- [x] CHK005 Are both record-only readings defined with their formulas, labels and above-goal flags? [Completeness, Spec §FR-006]
- [x] CHK006 Is every output that reports a crossing verdict listed (single, batch rows and strict, witness, rule record, runner row)? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK007 Is the goal comparator (strictly above, unrounded) stated, with the difference from research's ">=" explained? [Clarity, Spec §Clarifications]
- [x] CHK008 Are the status values ("held at O", "not widened", "velocity_range absent") defined? [Clarity, Data model]
- [x] CHK009 Is it clear that the gain records keep raw scores and only the goal comparison changes? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK010 Is the rules-stamp decision consistent across the spec, plan, research and contract (stamp unchanged, VRO_242 row)? [Consistency]
- [x] CHK011 Do FR-008 (byte-identical scores) and FR-007 (new keys) agree on what may change? [Consistency, Spec §FR-007/FR-008]
- [x] CHK012 Is the grandfathered-step behaviour consistent between User Story 2 and the Clarifications? [Consistency]

## Acceptance Criteria Quality

- [x] CHK013 Are SC-001..SC-005 measurable with exact counts or tolerances (0 flips, difference 0, 1e-6, 0/13, 5)? [Measurability, Spec §SC]
- [x] CHK014 Does each user story have an independent test and Given/When/Then scenarios? [Acceptance Criteria]

## Scenario and Edge Case Coverage

- [x] CHK015 Are the widened, equal, narrowed and absent cases all covered by requirements and tests? [Coverage, Spec §FR-009]
- [x] CHK016 Are mixed presence (term on one side only), missing weight, weight mismatch, an unscorable O and exact-goal equality addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK017 Is batch-mode O defined? [Coverage, Spec §Clarifications]

## Non-Functional, Privacy and Dependencies

- [x] CHK018 Is it stated that Music's charts and per-title scores never enter the repository, and only the hash and counts are committed? [Privacy, Spec §FR-010]
- [x] CHK019 Is it stated that the product C++ and Qt-free core are untouched and no extra scorer starts are needed? [Constraint, Plan]
- [x] CHK020 Are the linearity assumption and the MG-3691 relationship documented? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
