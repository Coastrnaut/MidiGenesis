# Requirements Quality Checklist: Stats oracle adjustments, bootstrap and parity (MG-1048)

**Purpose**: Unit tests for the requirements of the adjustments, the bootstrap modes and the three-way parity
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied, not that code exists.
Defaults taken (no interaction): depth standard, audience reviewer.

## Requirement Completeness

- [x] CHK001 Is a cited source named for every new method and for the generator? [Completeness, Spec §Background, Plan research R1]
- [x] CHK002 Are AC04, AC05 and AC06 each mapped to named tests? [Completeness, Spec §Acceptance-to-test map]
- [x] CHK003 Are all refusal cases (empty family, p out of range, bad index matrix, empty cluster) listed with exit codes? [Completeness, Spec §US1 #4, §US2 #5]
- [x] CHK004 Are the parity case sources enumerated (MG-721 ids, D/S/P sets, runtime pins) and limited to the oracle's 13 methods? [Completeness, Spec §US3 #1, §FR-007]

## Requirement Clarity

- [x] CHK005 Is tie handling for Holm and BH defined (order, equal adjusted values)? [Clarity, Spec §Edge Cases, §FR-001]
- [x] CHK006 Is the Monte Carlo tolerance a formula fixed before any run, with resample count and seed? [Clarity, Spec §FR-004, Plan research R3]
- [x] CHK007 Is the continuous parity tolerance unambiguous (max of 4 ULP and relative 1e-12)? [Clarity, Spec §US3 #1]
- [x] CHK008 Is the quantile rule's source fixed (MG-721 contract text, quoted)? [Clarity, Spec §FR-014]

## Requirement Consistency

- [x] CHK009 Are the method count (9 + 4 = 13) and the not-in-oracle list (7 ids + BCa) consistent across spec and plan? [Consistency, Spec §FR-009, Plan research R4]
- [x] CHK010 Is the Python-leg Not Run rule consistent with the existing `governance.r6_stats_parity` rule and with failing on product-versus-native differences? [Consistency, Spec §FR-008]
- [x] CHK011 Do the timeouts agree between spec SC-005, plan and quickstart? [Consistency]

## Acceptance Criteria Quality

- [x] CHK012 Are mutation outcomes countable (2/2) and each tied to goldens it must break? [Measurability, Spec §FR-006, §SC-002]
- [x] CHK013 Is "planted wrong product value" measurable per method group (both legs flag it)? [Measurability, Spec §US3 #2, §SC-004]
- [x] CHK014 Are golden counts stated per area (6 adjustment, 6 bootstrap exact)? [Measurability, Spec §FR-005]

## Scenario and Edge Case Coverage

- [x] CHK015 Are degenerate bootstrap inputs (one unit, all equal) specified? [Edge Case, Spec §Edge Cases]
- [x] CHK016 Is the behaviour on a Monte Carlo bound outside tolerance defined (finding, not tolerance change)? [Exception Flow, Spec §Edge Cases]

## Dependencies and Assumptions

- [x] CHK017 Is the MG-1042 dependency stated with what waits on it (exact-mode goldens and code)? [Dependency, Spec §Clarifications, §Assumptions]
- [x] CHK018 Are the shared-file orders (S11 governance list, S18 guard) stated? [Dependency, Spec §Assumptions, §FR-010]
- [x] CHK019 Is the read rule for the author (no product stats bodies, no stats.py bodies) stated, and reconciled with the parity driver needing to call stats.py? [Assumption, Spec §FR-012]
- [x] CHK020 Is keeping `stats.py` and the MG-721 files unchanged stated? [Constraint, Spec §FR-011]

## Research objection, interim ruling and protocol review (2026-12-09 via PM)

- [x] CHK021 Is `bca_ci` fully defined (statistic, z0 rule, acceleration, adjusted levels, quantile rule, both modes, result fields)? [Completeness, Spec §FR-015]
- [x] CHK022 Are the percentile-fallback triggers (fewer than 20 non-zero, z0 not finite) and their output marking specified, with goldens at 19 and 20? [Edge Case, Spec §FR-015, §Clarifications]
- [x] CHK023 Is the BCa Monte Carlo check stated so it does not rely on an unenumerable exact distribution? [Clarity, Spec §Clarifications, §FR-015]
- [x] CHK024 Is `icc_oneway` defined with the unbalanced n0 term, refusals, an undefined case and a published anchor? [Completeness, Spec §FR-016]
- [x] CHK025 Is the not-in-oracle list built from both the MG-721 ids and the product's header declarations, with research's ruling as the reason for each id? [Coverage, Spec §FR-009]
- [x] CHK026 Is the product's BCa fallback difference recorded as a product finding rather than a tolerance change? [Consistency, Spec §Clarifications, §FR-009]
- [x] CHK027 Are the divergence classes and research's ruling role specified, with no silent golden or oracle edit? [Completeness, Spec §FR-018]
- [x] CHK028 Do method counts agree across user stories, FRs and SCs (17 methods, 13 with MG-721 cases, at least 19 goldens)? [Consistency, Spec §US3, §SC-001, §SC-003]
- [x] CHK029 Are the forbidden build and data paths stated as a requirement? [Constraint, Spec §FR-017]

## Notes

- Evaluated before /speckit-tasks: 20/20 after fixes (CHK006 seed and stream in FR-004; CHK009 the not-in-oracle list is 8 named MG-721 ids plus BCa, and clopper_pearson_ci has no MG-721 case; CHK019 parity driver uses the existing test's call surface, not stats.py bodies).
- Re-evaluated after the research objection, interim ruling and protocol review (2026-12-09 via PM): 29/29. CHK009's counts (13 methods, 8 ids plus BCa) are superseded by CHK028 (17 methods, 13 with MG-721 cases, 7 ids plus the product census); the spec states only the new counts.
