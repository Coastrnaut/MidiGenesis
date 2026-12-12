# Experiment Requirements Quality Checklist: Concurrent role realisation from one MGL plan

**Purpose**: Unit tests for the requirements of MG-1276 (experiment validity, offline guard, reproducibility)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are both arms defined with the same inputs (plan, base, budget) so the comparison is matched? [Completeness, Spec FR-001, FR-003, FR-004]
- [ ] CHK002 Are the per-track score fields listed, including the percussion case? [Completeness, Spec FR-005, Clarifications]
- [ ] CHK003 Is the merge-check reference version (what findings are compared against) stated? [Completeness, Clarifications]
- [ ] CHK004 Are all refusal codes and their order relative to any provider call stated? [Completeness, Spec FR-002]

## Requirement Clarity

- [ ] CHK005 Is the role assigned to each track defined by a rule rather than left open? [Clarity, Clarifications]
- [ ] CHK006 Is "dry plan" defined (what it lists, zero calls)? [Clarity, Spec FR-006]

## Requirement Consistency

- [ ] CHK007 Do spec FR-005 and data-model.md agree on which arms report a per-track outcome? [Consistency]
- [ ] CHK008 Is the interaction with the MG-1237 context check stated so concurrent tracks are not wrongly held back? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK009 Does AC-1 have a planted clash that proves the merge check runs on the concurrent arm? [Measurability, Spec US1, SC-002]
- [ ] CHK010 Does AC-2 have a planted non-mock provider with a measurable 0-send outcome? [Measurability, Spec US2, SC-003]
- [ ] CHK011 Is reproducibility measurable (identical digests over repeated runs)? [Measurability, Spec SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK012 Are invalid plans, no pitched tracks and quarantined answers covered? [Coverage, Spec Edge Cases]

## Non-Functional and Dependencies

- [ ] CHK013 Is the "descriptors, not quality judgements" limit and the no-paid-run rule stated? [Assumption, Spec Assumptions]
- [ ] CHK014 Is the fixture (synthetic plan) named and committed rather than generated ad hoc? [Traceability, Spec US1]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
