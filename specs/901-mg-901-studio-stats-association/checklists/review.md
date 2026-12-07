# Review Checklist: `studio stats association` (MG-901)

**Purpose**: Requirements-quality review (numeric parity, input validation, catalog and envelope, condition 9 real
captures, error handling) before tasks and implement
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean implementation is
done. `/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [x] CHK001 - Is the result block of every method named (estimate, n, row, known_groups, kappa, test, matrix, effective_number, linkage, clusters, effective_number_ci, mtmm)? [Completeness, Spec §FR-002..FR-008]
- [x] CHK002 - Are the inputs of every method and their defaults (resamples, seed, level, mu, max_unknown, min_abs_rho) named? [Completeness, Spec §FR-002..FR-008, Key Entities]
- [x] CHK003 - Are registered-constant overrides listed for every constant an option can change? [Completeness, Spec §FR-013]
- [x] CHK004 - Are both studio hosts and the no-song mode required? [Completeness, Spec §FR-001]

## Requirement Clarity

- [x] CHK005 - Is "bit for bit" defined, including int versus float type, NaN/infinity as null and undefined correlations as null? [Clarity, Spec §FR-009]
- [x] CHK006 - Is it stated when the costly bootstrap row is computed? [Clarity, Spec §Clarifications, FR-002]
- [x] CHK007 - Are the accepted kappa rating types and the category order stated? [Clarity, Spec §FR-005, Clarifications]
- [x] CHK008 - Is the shape of `songs`, `clusters` of pairs and `records` defined? [Clarity, Spec §FR-002, FR-004, FR-007]
- [x] CHK009 - Is the table shape (metric to song to number or null) and the treatment of booleans and other types defined? [Clarity, Spec §FR-012]

## Requirement Consistency

- [x] CHK010 - Do FR-012 refusals agree with the clarifications (one input shape per method; ratings all strings or all integers)? [Consistency]
- [x] CHK011 - Is the plan's option naming (`--table`, `--matrix`, `--effective-number`, `--clusters`) reconciled with the params? [Consistency, Spec §Assumptions]
- [x] CHK012 - Are the reference-file names consistent between User Story 2, FR-010 and SC-001? [Consistency]

## Acceptance Criteria Quality

- [x] CHK013 - Does each user story have Given/When/Then scenarios with concrete inputs? [Acceptance Criteria]
- [x] CHK014 - Are the success criteria measurable (100% of cases, fields identical, timing with size and machine)? [Measurability, Spec §SC-001..SC-005]
- [x] CHK015 - Are the CTest names that carry the evidence named? [Traceability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK016 - Are constant sides, different lengths and ties covered for Spearman and Kendall? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Are ICC with one cluster or no replicate, cluster mean t with fewer than 2 clusters or no variation, kappa with no items or one category covered? [Edge Case, Spec §Edge Cases]
- [x] CHK018 - Are matrix exclusions (constant, mostly unknown) and undefined rho in linkage and eigenvalues covered? [Edge Case, Spec §US3, Edge Cases]
- [x] CHK019 - Are known groups with fewer than 2 songs covered? [Edge Case, Spec §Edge Cases]

## Error Handling

- [x] CHK020 - Are exit codes and error codes defined for each refusal class and for an unexpected computation error? [Completeness, Spec §FR-012, FR-014]

## Catalog, Condition 9 and Constraints

- [x] CHK021 - Are the catalog requirements (closed params schema, result schema id, side effect, exit codes, executed examples, regenerated docs and client) complete? [Completeness, Spec §FR-014]
- [x] CHK022 - Does condition 9 require every result key in a real-studio capture on synthetic input with a failing key-presence check? [Completeness, Spec §FR-015]
- [x] CHK023 - Are the oracle-unchanged, Qt-free core and no-standard-distribution constraints stated, and the data limited to synthetic and planted inputs? [Constraint, Spec §FR-016, Assumptions]
- [x] CHK024 - Is the scope boundary (monotonicity, pearson_r alone, correlation TOST out) stated? [Scope, Spec §Assumptions]

## Notes

Review 2026-12-07 (slot-2, autonomous): CHK002 (bootstrap defaults), CHK009 (booleans in the table) and CHK020 (exit 1
meaning) failed first and were fixed in spec.md FR-002 and FR-012; the other items were met as written. 24/24.
