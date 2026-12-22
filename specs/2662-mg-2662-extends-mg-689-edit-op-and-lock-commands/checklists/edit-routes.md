# Edit Routes and Sibling Identity Checklist: MG-2662

**Purpose**: Requirements-quality review of both-route refusal and look-alike sibling identity
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met.

## Requirement Completeness

- [x] CHK001 - Is the fixed set of invalid examples listed in full, one per refusal class? [Completeness, Spec §FR-001, data-model.md]
- [x] CHK002 - Are both routes named precisely enough that a reader knows which code path each case drives? [Completeness, Spec §Assumptions, research.md R1]
- [x] CHK003 - Is the look-alike pair defined by every attribute that must match and the one that differs? [Completeness, Spec §User Story 2]

## Requirement Clarity

- [x] CHK004 - Is "no state change" defined measurably for each route? [Clarity, Spec §Clarifications, FR-001]
- [x] CHK005 - Is "the same refusal class" defined by concrete codes on each side? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is "separate from a full-score replacement" turned into checkable identity conditions? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK007 - Are the exit codes and error codes consistent with MG-689's published contract (5 validation, 7 locked/stale)? [Consistency, Spec §FR-007, contracts/test-contract.md]
- [x] CHK008 - Does the range example avoid being refused by the schema instead of the edit rule, so it tests the same rule on both routes? [Consistency, research.md R2]

## Acceptance Criteria Quality

- [x] CHK009 - Is a planted fault named for each new check? [Measurability, Spec §SC-003, quickstart.md]
- [x] CHK010 - Are the existing tests proving AC-3 and AC-4 named exactly? [Traceability, Spec §FR-006]

## Scenario and Edge Case Coverage

- [x] CHK011 - Is the stale-base refusal required on the look-alike fixture, not only on MG-689's? [Coverage, Spec §FR-005]
- [x] CHK012 - Is atomicity of a multi-op file with a later invalid op addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is it stated that no lock check or refusal is weakened? [Constraint, Spec §FR-007]

## Notes

- Reviewed by the feature agent before analyze.
