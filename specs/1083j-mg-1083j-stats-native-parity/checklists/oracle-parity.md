# Oracle Parity Requirements Checklist: Native parity coverage for more stats methods

**Purpose**: Unit tests for the requirements of MG-1083j (oracle independence, tolerances, parity coverage, findings)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Are all nine new oracle methods named with their result fields and refusals? [Completeness, Spec §FR-001, data-model.md]
- [x] CHK002 - Is the minimum contract content per method (ordinary golden, edge golden, planted golden, refusal) stated? [Completeness, Spec §FR-002]
- [x] CHK003 - Does the spec state which stats.py functions become covered and which coverage notes ("estimate only") apply? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK004 - Is "independent" defined by an explicit list of files that may and may not be read? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is each method's definition (tie rule, degrees of freedom, interval construction) stated precisely enough to hand-work a golden? [Clarity, Spec §Clarifications]
- [x] CHK006 - Are the tolerance classes per field type named with numeric values and the rule that they are fixed before the first run? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK007 - Do the method count in SC-002 (26) and the nine added to the existing 17 agree? [Consistency, Spec §SC-002, §FR-001]
- [x] CHK008 - Is the null convention for undefined/infinite values consistent between Edge Cases, Clarifications and the data model? [Consistency]

## Acceptance Criteria Quality

- [x] CHK009 - Are the success criteria measurable as counts reported by the named checks (covered count, methods, disagreements, planted caught)? [Measurability, Spec §SC-001..SC-004]

## Scenario and Edge Case Coverage

- [x] CHK010 - Are the edge inputs (constant side, empty group, c = 0, b = c = 0, empty arm, one cluster, one category) listed for the methods they affect? [Coverage, Spec §Edge Cases]
- [x] CHK011 - Is the Python leg Not Run case specified as never passing? [Coverage, Spec §Edge Cases]

## Findings and Remaining Work

- [x] CHK012 - Is the content of a finding (method, input, values, tolerance, proposed class) and its place specified? [Completeness, Spec §FR-006, §Clarifications]
- [x] CHK013 - Is it explicit that stats.py, its reference files, expected values and product statistics do not change, and tolerances are never widened? [Clarity, Spec §FR-003, §FR-006]
- [x] CHK014 - Is the time-box behaviour (FR order, remaining list with estimates) stated? [Completeness, Spec §Clarifications, §FR-009]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
