# Experiment Requirements Quality Checklist: Concurrent role realisation from one MGL plan

**Purpose**: Unit tests for the requirements of MG-1276 (experiment validity, offline guard, reproducibility)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are both arms defined with the same inputs (plan, base, budget) so the comparison is matched? [Completeness, Spec FR-001, FR-003, FR-004] (reader ae11, 2026-12-23)
- [x] CHK002 Are the per-track score fields listed, including the percussion case? [Completeness, Spec FR-005, Clarifications] (reader ae11, 2026-12-23)
- [x] CHK003 Is the merge-check reference version (what findings are compared against) stated? [Completeness, Clarifications] (reader ae11, 2026-12-23)
- [x] CHK004 Are all refusal codes and their order relative to any provider call stated? [Completeness, Spec FR-002] (reader ae11, 2026-12-23)

## Requirement Clarity

- [x] CHK005 Is the role assigned to each track defined by a rule rather than left open? [Clarity, Clarifications] (reader ae11, 2026-12-23)
- [x] CHK006 Is "dry plan" defined (what it lists, zero calls)? [Clarity, Spec FR-006] (reader ae11, 2026-12-23)

## Requirement Consistency

- [x] CHK007 Do spec FR-005 and data-model.md agree on which arms report a per-track outcome? [Consistency] (reader ae11, 2026-12-23)
- [x] CHK008 Is the interaction with the MG-1237 context check stated so concurrent tracks are not wrongly held back? [Consistency, Clarifications] (reader ae11, 2026-12-23)

## Acceptance Criteria Quality

- [x] CHK009 Does AC-1 have a planted clash that proves the merge check runs on the concurrent arm? [Measurability, Spec US1, SC-002] (reader ae11, 2026-12-23)
- [x] CHK010 Does AC-2 have a planted non-mock provider with a measurable 0-send outcome? [Measurability, Spec US2, SC-003] (reader ae11, 2026-12-23)
- [x] CHK011 Is reproducibility measurable (identical digests over repeated runs)? [Measurability, Spec SC-004] (reader ae11, 2026-12-23)

## Scenario and Edge Case Coverage

- [x] CHK012 Are invalid plans, no pitched tracks and quarantined answers covered? [Coverage, Spec Edge Cases] (reader ae11, 2026-12-23)

## Non-Functional and Dependencies

- [x] CHK013 Is the "descriptors, not quality judgements" limit and the no-paid-run rule stated? [Assumption, Spec Assumptions] (reader ae11, 2026-12-23)
- [x] CHK014 Is the fixture (synthetic plan) named and committed rather than generated ad hoc? [Traceability, Spec US1] (reader ae11, 2026-12-23)

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Review 2026-12-12 (feature agent, before analyze): 13 items met as written. CHK007 was a conflict: spec FR-005
  gave an outcome only for the concurrent arm while data-model.md gives one for both; FR-005 now matches the data
  model (both arms); then ticked.
