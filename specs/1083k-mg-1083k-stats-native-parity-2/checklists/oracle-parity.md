# Oracle Parity Requirements Checklist: Native parity coverage, second slice

**Purpose**: Unit tests for the requirements of MG-1083k (oracle independence, tolerances, parity coverage, findings)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Are all six new oracle methods named with their result fields and refusals? [Completeness, Spec §FR-001, data-model.md]
- [x] CHK002 - Is the minimum contract content per method (ordinary golden, edge golden, planted golden, refusal) stated? [Completeness, Spec §FR-002]
- [x] CHK003 - Does the spec state which stats.py functions become covered and which partial-coverage notes ("exact branch only", "estimate only") apply? [Completeness, Spec §FR-007]
- [x] CHK004 - Are the product result paths compared for each new method documented? [Completeness, contracts/oracle-methods.md]

## Requirement Clarity

- [x] CHK005 - Is "independent" defined by an explicit list of files that may and may not be read? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is each method's definition (permutation extremeness rule and its floating tie tolerance, trinomial power sum and rejection rule, pooling rule of known groups, the three half-width formulas and their z) stated precisely enough to hand-work a golden? [Clarity, Spec §Clarifications]
- [x] CHK007 - Are the tolerance classes per field type named with numeric values and the rule that they are fixed before the first run? [Clarity, Spec §FR-003, §Clarifications]
- [x] CHK008 - Is the default of every optional argument (alternative, alpha, z, level) stated? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK009 - Do the method count in SC-002 (32) and the six added to the existing 26 agree, and the coverage count 23 with the six newly covered functions added to 17? [Consistency, Spec §SC-001, §SC-002, §FR-007]
- [x] CHK010 - Are the result fields of each method consistent between the spec Clarifications and the data model? [Consistency]

## Acceptance Criteria Quality

- [x] CHK011 - Are the success criteria measurable as counts reported by the named checks (covered count, methods, disagreements, planted caught per family)? [Measurability, Spec §SC-001..SC-004]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are the edge inputs (no non-zero difference, floating ties, p_b = p_c = 0, p_b + p_c = 1, empty pooled group, p at 0 or 1, n <= 3, abs(rho) = 1) listed for the methods they affect? [Coverage, Spec §Edge Cases]
- [x] CHK013 - Is it stated what happens when the oracle gives null and the product a finite value (recorded divergence, not dropped)? [Coverage, Spec §Clarifications]
- [x] CHK014 - Is the Python leg Not Run case specified as never passing? [Coverage, Spec §Edge Cases]

## Findings and Remaining Work

- [x] CHK015 - Is the content of a finding (method, input, values, tolerance, proposed class) and its place specified? [Completeness, Spec §FR-006, §Clarifications]
- [x] CHK016 - Is it explicit that stats.py, its reference files, expected values, product statistics and PD-01/PD-02 do not change, and tolerances are never widened? [Clarity, Spec §FR-003, §FR-006]
- [x] CHK017 - Is the time-box behaviour (scope order, remaining list with estimates) stated? [Completeness, Spec §Clarifications, §FR-009]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
