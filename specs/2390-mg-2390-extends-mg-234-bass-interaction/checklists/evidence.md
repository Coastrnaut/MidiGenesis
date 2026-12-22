# Evidence Requirements Checklist: MG-2390 Extends MG-234 Bass interaction

**Purpose**: Unit tests for the requirements of the cross-family independence of MG-234's evidence
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-quality item met, not that code is done.

## Requirement Completeness

- [x] CHK001 - Are all three families named with their exact member strategies and counts? [Completeness, Spec §SC-001, data-model.md]
- [x] CHK002 - Is the input set (contexts, seeds, registers) the separation uses defined, and is it the MG-234 set? [Completeness, Spec §US1 scenario 1, Clarifications Q2]
- [x] CHK003 - Is "independent coverage" given an operational definition? [Clarity, Spec §Assumptions]

## Requirement Clarity

- [x] CHK004 - Is "a property fails for a strategy" defined (at least one run where it does not hold)? [Clarity, Spec §FR-001]
- [x] CHK005 - Is it stated how a refused or empty run is counted (never as the property holding)? [Clarity, Spec §FR-002, research.md R3]

## Requirement Consistency

- [x] CHK006 - Do SC-001 (168 pairs) and SC-002 (28 strategies) agree with the family lists (11 + 3 + 14)? [Consistency, Spec §SC-001, §SC-002]
- [x] CHK007 - Is the excluded reverse direction (other families' properties on bass) consistent with the residual wording? [Consistency, Clarifications Q1]

## Acceptance Criteria Quality

- [x] CHK008 - Are both test names stated and the planted fault described (a vacuous property)? [Measurability, Spec §FR-004, contract]
- [x] CHK009 - Is the reported summary line specified so a reader sees the counts? [Measurability, Spec §FR-003, contract]

## Edge Case Coverage

- [x] CHK010 - Is the case of a strategy refusing every bass input addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK011 - Is it stated that no generator, golden or baseline fingerprint changes? [Constraint, Spec §FR-005]
- [x] CHK012 - Is a run-time bound given for the 700 runs (within the test timeout)? [Performance, plan.md Technical Context]

## Dependencies & Assumptions

- [x] CHK013 - Is the dependency on the passed MG-234 suite and on the MG-235/MG-236 suites documented? [Dependency, Spec header]

## Notes

- Reviewed by the feature agent right after generation; `/speckit-implement` reads but does not change markers.
