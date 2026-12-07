# Review Checklist: `studio stats proportion` (MG-900)

**Purpose**: Requirements-quality review (numeric parity, input validation, catalog and envelope, condition 9 real
captures, error handling) before tasks and implement
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean implementation is
done. `/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [x] CHK001 - Are the result fields of every form (single, paired, independent) named, including the MDE block's keys? [Completeness, Spec §FR-002..FR-004]
- [x] CHK002 - Is the not-estimable outcome defined for every form (no trials, no pairs, an empty arm) with its stats.py reason? [Completeness, Spec §FR-009]
- [x] CHK003 - Is the top-level `p` defined for every form, including not-estimable inputs? [Completeness, Spec §FR-005]
- [x] CHK004 - Is the treatment of a registered constant given another value (POWER_TARGET through mde_power) specified? [Gap, B1 overrides]
- [x] CHK005 - Are both studio hosts and the no-song mode required? [Completeness, Spec §FR-001]

## Requirement Clarity

- [x] CHK006 - Is "bit for bit" defined, including int versus float type and NaN/infinity as null? [Clarity, Spec §FR-006]
- [x] CHK007 - Is the Wilson z rule at level 0.95 versus other levels stated unambiguously, and the risk-difference z rule distinguished from it? [Clarity, Spec §Clarifications, Edge Cases]
- [x] CHK008 - Is the MDE rounding rule named (Python round to six decimals) with the null note text? [Clarity, Spec §FR-002]
- [x] CHK009 - Is what counts as an integer count stated (JSON integers only; booleans and 3.0 refused)? [Clarity, Spec §FR-009]
- [x] CHK010 - Is the 10,000 bound stated for counts and for totals of each form? [Clarity, Spec §FR-009]

## Requirement Consistency

- [x] CHK011 - Do FR-001 (forms) and FR-009 (refusals) agree on which options belong to which form (p0, mde_power, alpha only in the single form)? [Consistency]
- [x] CHK012 - Do the Clarifications (no clusters, McNemar three p values, Fisher p in the independent form) agree with FR-003..FR-005? [Consistency]
- [x] CHK013 - Is the input channel (`--params`, `--data FILE`) consistent with MG-898 decision D6 and MG-899? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK014 - Does each user story have Given/When/Then scenarios with concrete inputs? [Acceptance Criteria, Spec §User Stories]
- [x] CHK015 - Are the success criteria measurable (100% of cases, fields identical, timing with n and machine named)? [Measurability, Spec §SC-001..SC-005]
- [x] CHK016 - Are the CTest names that carry the evidence named? [Traceability, Spec §SC-005, FR-007, FR-008, FR-011]

## Scenario and Edge Case Coverage

- [x] CHK017 - Are p0 of 0 and 1, k = 0, k = n and n = 0 covered? [Edge Case, Spec §Edge Cases]
- [x] CHK018 - Are b = c = 0 and c = 0 with b > 0 covered for the odds ratio? [Edge Case, Spec §Edge Cases]
- [x] CHK019 - Are coefficient sizes beyond 64 bits and beyond a float covered, with the resulting exit code? [Edge Case, Spec §Edge Cases, FR-006]
- [x] CHK020 - Is a level other than 0.95 covered for every interval? [Coverage, Spec §FR-005]

## Error Handling

- [x] CHK021 - Are exit codes and error codes defined for each refusal class (params, unreadable data file, oracle error)? [Completeness, Spec §FR-009, FR-010]
- [x] CHK022 - Is it stated that stats.py exceptions are reported as errors and never replaced by invented values? [Clarity, Spec §Edge Cases]

## Catalog, Condition 9 and Constraints

- [x] CHK023 - Are the catalog requirements (closed params schema, result schema id, side effect, exit codes, executed examples, regenerated docs and client) complete? [Completeness, Spec §FR-010]
- [x] CHK024 - Does condition 9 require every result key in a real-studio capture on synthetic input, with a failing key-presence check for a missing key? [Completeness, Spec §FR-011]
- [x] CHK025 - Are the oracle-unchanged, Qt-free core and no-standard-distribution constraints stated, and the data sources limited to synthetic and planted inputs? [Constraint, Spec §FR-012, Assumptions]

## Notes

Review 2026-12-07 (slot-2, autonomous): CHK001 (MDE keys), CHK002 (paired and independent reasons), CHK003 (top-level
`p` when not estimable), CHK004 (POWER_TARGET override, new FR-013), CHK009 (JSON integers only), CHK011 (single-form
options refused elsewhere) and CHK021 (`studio.usage.data`) failed first and were fixed in spec.md FR-002, FR-005,
FR-009, FR-013 and data-model.md; the other items were met as written. 25/25.
