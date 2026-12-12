# Evidence-Honesty and Regression Checklist: MG-1136 E31 summary writes null for an empty arm

**Purpose**: Unit tests for the requirements of MG-1136 (null vs 0, byte identity, frozen records, named tests)
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text adequate; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are all summary fields that can receive an empty arm listed by name? [Completeness, Spec §FR-001]
- [x] CHK002 Is the shape of a no-source entry (field, n, reason) fully defined? [Completeness, Spec §FR-002, data-model.md]
- [x] CHK003 Is the presence rule for `secondary.no_source` (absent when nothing is empty) stated? [Completeness, Spec §FR-002]
- [x] CHK004 Are both outcomes (`not_estimable` and estimated) covered by the null rule? [Coverage, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK005 Is "empty arm" defined as "no values entered the mean" rather than "no cells"? [Clarity, Spec §FR-001]
- [x] CHK006 Is "byte-identical" tied to a concrete comparison (same canonical bytes for a run with no empty field)? [Clarity, Spec §FR-003, §SC-002]
- [x] CHK007 Is the order of `no_source` entries specified? [Clarity, data-model.md]

## Requirement Consistency

- [x] CHK008 Is the b63 request for `n` beside every mean reconciled with the byte-identity acceptance? [Consistency, Spec §Clarifications]
- [x] CHK009 Is the missing-`evaluations` rule consistent between Edge Cases, Assumptions and Clarifications? [Consistency]
- [x] CHK010 Do `conformance.json` and `secondary.conformance` follow the same null rule? [Consistency, contracts/e31-summary.md]

## Acceptance Criteria Quality

- [x] CHK011 Is each acceptance scenario traceable to a b63 test id (C1, C2, C3, C5)? [Traceability, Spec §User Stories]
- [x] CHK012 Are SC-001..SC-003 measurable with a count or byte comparison? [Measurability, Spec §SC]
- [x] CHK013 Does the spec name the tests that prove each requirement (new and existing)? [Traceability, Spec §FR-006]

## Scenario and Edge Case Coverage

- [x] CHK014 Is a true 0.0 mean distinguished from no source? [Edge Case, Spec §FR-004]
- [x] CHK015 Is the mixed case (one arm empty, another not) addressed? [Edge Case, Spec §Edge Cases]

## Dependencies and Constraints

- [x] CHK016 Is the frozen-record and registered-entry protection stated? [Constraint, Spec §FR-005]
- [x] CHK017 Is the effect on the migration equivalence test (old oracle writes 0) addressed? [Dependency, Spec §Assumptions, research.md R4]
- [x] CHK018 Is the relation to MG-1138 (new entry version) stated? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
