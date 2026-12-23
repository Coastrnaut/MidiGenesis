# Requirements Review Checklist: MG-1458 Name what bound two near-identical variants

**Purpose**: Unit tests for the requirements of the binding-constraint note and the proposed splits
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Is "nearly identical" defined with a number and a comparison rule? [Completeness, Spec §FR-001]
- [x] CHK002 Is each constraint kind (lock, range, plan field) defined with its threshold or field list? [Completeness, Spec §FR-002]
- [x] CHK003 Is the "variant fixture set" defined with its case counts per kind? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [x] CHK004 Is it clear what counts as naming the planted constraint when several are named? [Clarity, Spec §Clarifications]
- [x] CHK005 Is the no-constraint outcome worded as information rather than a warning? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK006 Is the strength order of constraints consistent between the edge cases and the scoring rule? [Consistency, Spec §Edge Cases, §Clarifications]
- [x] CHK007 Are the success criteria counts consistent with the fixture table (10 + 2 + 2)? [Consistency, Spec §SC-001..003, §Clarifications]

## Scenario and Edge Coverage

- [x] CHK008 Are identical variants, fewer than two stored variants and old records covered? [Coverage, Spec §Edge Cases]

## Scope and Splits

- [x] CHK009 Are AC-2, AC-3, AC-4 assigned to named splits with their core dependencies? [Scope, Spec §Scope of this feature]

## Non-Functional and Safety

- [x] CHK010 Is it stated that nothing is stored and no provider is called? [Safety, Spec §FR-004, §FR-005]
- [x] CHK011 Is it stated that the thresholds read no metric registry row and nothing the CHART reads? [Governance, Spec §Assumptions]

## Notes

- Reviewed against spec and plan: all items met; no spec change needed.
- `/speckit-implement` reads checklist state but does not modify markers.
