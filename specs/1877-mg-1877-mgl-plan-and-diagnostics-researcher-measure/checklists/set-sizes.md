# Set sizes Checklist: n beside set-versus-set results (MG-1877)

**Purpose**: Unit tests for the requirements of the set-size reporting and the AC-2 evidence
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item met; it does not mean the code is done.

## Completeness

- [x] CHK001 - Are the comparisons that count as set-versus-set named, with the ones excluded and why? [Completeness, Spec §Scope, §Edge Cases]
- [x] CHK002 - Are the names of both counts and where they appear specified? [Completeness, Spec §FR-001, §Clarifications]
- [x] CHK003 - Is the AC-2 evidence named (which features, which record fields) and the remaining reader link named as a split? [Completeness, Spec §Scope]

## Clarity

- [x] CHK004 - Is "n" defined as the values that entered the estimate, after non-numeric entries are dropped? [Clarity, Spec §FR-002]
- [x] CHK005 - Is the empty-set case defined (n 0, estimate undefined as today)? [Clarity, Spec US1 scenario 4]

## Consistency

- [x] CHK006 - Do the clarification (catalog unchanged) and FR-006 agree, with no requirement left asking for a catalog change? [Consistency, Spec §Clarifications, §FR-006]
- [x] CHK007 - Is the parity oracle's change stated so the two sides stay equal? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [x] CHK008 - Is the test named and its planted failure (output without the counts) described? [Measurability, Spec §FR-005, §SC-002]
- [x] CHK009 - Are the unchanged outputs countable (other methods byte-identical)? [Measurability, Spec §FR-003, §SC-003]

## Dependencies and Scope

- [x] CHK010 - Is the shared studio file and its owner named, with the change kept to one branch? [Dependency, Spec §Assumptions]
- [x] CHK011 - Are offline and 0 USD stated? [Assumption, Spec §Assumptions]
- [x] CHK012 - Is it stated that past MG-286 cells are not rewritten? [Scope, Spec §Scope]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
