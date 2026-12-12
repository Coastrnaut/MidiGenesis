# Merge Requirements Quality Checklist: Parallel role merge reports harmonic-context conflicts

**Purpose**: Unit tests for the requirements of MG-1237 (merge correctness, determinism, test evidence)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Is the set of roles that change harmonic context listed explicitly, with the override rule? [Completeness, Spec FR-001]
- [ ] CHK002 Is "context bars" defined in terms of what a result touches? [Completeness, Spec FR-002]
- [ ] CHK003 Is the fate of a stale result (stored, not merged) stated? [Completeness, Spec FR-004]
- [ ] CHK004 Are all conflict kinds named with their meaning? [Completeness, Spec FR-005]

## Requirement Clarity

- [ ] CHK005 Is "earlier" defined as plan (merge) order rather than completion order? [Clarity, Spec FR-003, Clarifications]
- [ ] CHK006 Is "percussion" defined precisely enough to decide every track? [Clarity, Spec Assumptions]
- [ ] CHK007 Is it unambiguous which earlier result is named when several qualify? [Clarity, data-model.md]

## Requirement Consistency

- [ ] CHK008 Is the order of the overlap rule and the context rule stated, and consistent with MG-373's contract? [Consistency, Spec Edge Cases, contracts/parallel-context.md]
- [ ] CHK009 Do the digest requirements keep existing digests unchanged and agree between spec and contract? [Consistency, Spec FR-006]

## Acceptance Criteria Quality

- [ ] CHK010 Does each ledger AC map to a named test case with a planted failure? [Measurability, Spec US1/US2]
- [ ] CHK011 Are determinism criteria quantified (workers, runs, identical digests)? [Measurability, Spec SC-001]

## Scenario and Edge Case Coverage

- [ ] CHK012 Are reverse plan order, two harmony jobs, analysis/quarantined/failed jobs and non-merged harmony results covered? [Coverage, Spec Edge Cases]
- [ ] CHK013 Is the effect on the full-song workflow addressed? [Coverage, Spec Assumptions]

## Non-Functional and Dependencies

- [ ] CHK014 Is the no-provider/no-network constraint stated? [Non-Functional, Spec FR-008]
- [ ] CHK015 Is the assumption that role results are note patches documented with its source? [Assumption, Spec Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
