# Merge Requirements Quality Checklist: Parallel role merge reports harmonic-context conflicts

**Purpose**: Unit tests for the requirements of MG-1237 (merge correctness, determinism, test evidence)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is the set of roles that change harmonic context listed explicitly, with the override rule? [Completeness, Spec FR-001] (reader ae11, 2026-12-23)
- [x] CHK002 Is "context bars" defined in terms of what a result touches? [Completeness, Spec FR-002] (reader ae11, 2026-12-23)
- [x] CHK003 Is the fate of a stale result (stored, not merged) stated? [Completeness, Spec FR-004] (reader ae11, 2026-12-23)
- [x] CHK004 Are all conflict kinds named with their meaning? [Completeness, Spec FR-005] (reader ae11, 2026-12-23)

## Requirement Clarity

- [x] CHK005 Is "earlier" defined as plan (merge) order rather than completion order? [Clarity, Spec FR-003, Clarifications] (reader ae11, 2026-12-23)
- [x] CHK006 Is "percussion" defined precisely enough to decide every track? [Clarity, Spec Assumptions] (reader ae11, 2026-12-23)
- [x] CHK007 Is it unambiguous which earlier result is named when several qualify? [Clarity, data-model.md] (reader ae11, 2026-12-23)

## Requirement Consistency

- [x] CHK008 Is the order of the overlap rule and the context rule stated, and consistent with MG-373's contract? [Consistency, Spec Edge Cases, contracts/parallel-context.md] (reader ae11, 2026-12-23)
- [x] CHK009 Do the digest requirements keep existing digests unchanged and agree between spec and contract? [Consistency, Spec FR-006] (reader ae11, 2026-12-23)

## Acceptance Criteria Quality

- [x] CHK010 Does each ledger AC map to a named test case with a planted failure? [Measurability, Spec US1/US2] (reader ae11, 2026-12-23)
- [x] CHK011 Are determinism criteria quantified (workers, runs, identical digests)? [Measurability, Spec SC-001] (reader ae11, 2026-12-23)

## Scenario and Edge Case Coverage

- [x] CHK012 Are reverse plan order, two harmony jobs, analysis/quarantined/failed jobs and non-merged harmony results covered? [Coverage, Spec Edge Cases] (reader ae11, 2026-12-23)
- [x] CHK013 Is the effect on the full-song workflow addressed? [Coverage, Spec Assumptions] (reader ae11, 2026-12-23)

## Non-Functional and Dependencies

- [x] CHK014 Is the no-provider/no-network constraint stated? [Non-Functional, Spec FR-008] (reader ae11, 2026-12-23)
- [x] CHK015 Is the assumption that role results are note patches documented with its source? [Assumption, Spec Assumptions] (reader ae11, 2026-12-23)

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Review 2026-12-12 (feature agent, before analyze): all 15 items met by spec.md, data-model.md and
  contracts/parallel-context.md as written; no spec change needed. CHK007 is answered in data-model.md (first
  qualifying merged result in merge order).
