# Requirements Quality Checklist: Stats oracle adjustments, bootstrap and parity (MG-1048)

**Purpose**: Unit tests for the requirements of the adjustments, the bootstrap modes and the three-way parity
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied, not that code exists.
Defaults taken (no interaction): depth standard, audience reviewer.

## Requirement Completeness

- [ ] CHK001 Is a cited source named for every new method and for the generator? [Completeness, Spec §Background, Plan research R1]
- [ ] CHK002 Are AC04, AC05 and AC06 each mapped to named tests? [Completeness, Spec §Acceptance-to-test map]
- [ ] CHK003 Are all refusal cases (empty family, p out of range, bad index matrix, empty cluster) listed with exit codes? [Completeness, Spec §US1 #4, §US2 #5]
- [ ] CHK004 Are the parity case sources enumerated (MG-721 ids, D/S/P sets, runtime pins) and limited to the oracle's 13 methods? [Completeness, Spec §US3 #1, §FR-007]

## Requirement Clarity

- [ ] CHK005 Is tie handling for Holm and BH defined (order, equal adjusted values)? [Clarity, Spec §Edge Cases, §FR-001]
- [ ] CHK006 Is the Monte Carlo tolerance a formula fixed before any run, with resample count and seed? [Clarity, Spec §FR-004, Plan research R3]
- [ ] CHK007 Is the continuous parity tolerance unambiguous (max of 4 ULP and relative 1e-12)? [Clarity, Spec §US3 #1]
- [ ] CHK008 Is the quantile rule's source fixed (MG-721 contract text, quoted)? [Clarity, Spec §FR-014]

## Requirement Consistency

- [ ] CHK009 Are the method count (9 + 4 = 13) and the not-in-oracle list (7 ids + BCa) consistent across spec and plan? [Consistency, Spec §FR-009, Plan research R4]
- [ ] CHK010 Is the Python-leg Not Run rule consistent with the existing `governance.r6_stats_parity` rule and with failing on product-versus-native differences? [Consistency, Spec §FR-008]
- [ ] CHK011 Do the timeouts agree between spec SC-005, plan and quickstart? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK012 Are mutation outcomes countable (2/2) and each tied to goldens it must break? [Measurability, Spec §FR-006, §SC-002]
- [ ] CHK013 Is "planted wrong product value" measurable per method group (both legs flag it)? [Measurability, Spec §US3 #2, §SC-004]
- [ ] CHK014 Are golden counts stated per area (6 adjustment, 6 bootstrap exact)? [Measurability, Spec §FR-005]

## Scenario and Edge Case Coverage

- [ ] CHK015 Are degenerate bootstrap inputs (one unit, all equal) specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 Is the behaviour on a Monte Carlo bound outside tolerance defined (finding, not tolerance change)? [Exception Flow, Spec §Edge Cases]

## Dependencies and Assumptions

- [ ] CHK017 Is the MG-1042 dependency stated with what waits on it (exact-mode goldens and code)? [Dependency, Spec §Clarifications, §Assumptions]
- [ ] CHK018 Are the shared-file orders (S11 governance list, S18 guard) stated? [Dependency, Spec §Assumptions, §FR-010]
- [ ] CHK019 Is the read rule for the author (no product stats bodies, no stats.py bodies) stated, and reconciled with the parity driver needing to call stats.py? [Assumption, Spec §FR-012]
- [ ] CHK020 Is keeping `stats.py` and the MG-721 files unchanged stated? [Constraint, Spec §FR-011]

## Notes

- Evaluated right after generation, before /speckit-tasks and /speckit-analyze.
