# Experiment Requirements Checklist: E43 known-groups and graded sensitivity

**Purpose**: Unit tests for the E43 requirements (preregistration fidelity, holdout safety, outcome rules, evidence, offline)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it says nothing about implementation.

## Preregistration fidelity

- [x] CHK001 - Is the primary metric (mean signed rho minus 0.8, one-sided exact Wilcoxon over holdout songs, Hodges-Lehmann shift) stated as in the frozen entry? [Completeness, Spec §FR-004]
- [x] CHK002 - Are the strata, seeds (20261203..05) and levels 0..5 specified, with H and M never pooled? [Clarity, Spec §FR-002]
- [x] CHK003 - Is the fallback method (exact sign test) and when it applies specified? [Completeness, Spec §FR-004]
- [x] CHK004 - Are the secondaries (verdict rule, permutation p with BH, known groups, violations, dead zones, leakage, controls, H-M agreement, RT-C15-2, RT-C16-1) each defined? [Coverage, Spec §FR-007]
- [x] CHK005 - Are mismatches between the frozen entry and what can be built stated without editing the entry? [Traceability, Plan §Preregistration mismatches]
- [x] CHK006 - Is the construct-to-metric map required to be fixed before any run and recorded in the result? [Clarity, Spec §FR-003]

## Holdout safety

- [x] CHK007 - Does the spec forbid reading holdout songs unless the unseal is verified, and define the outcome otherwise? [Completeness, Spec §FR-002, US1-3]
- [x] CHK008 - Is it stated that tests use only a synthetic stand-in holdout and never the real sealed set? [Clarity, Spec §Divergence note]
- [x] CHK009 - Is it stated that no holdout content enters the evidence? [Gap, Spec §FR-009]

## Outcome rules

- [x] CHK010 - Are support, null, contrary and not_estimable each defined by measurable conditions? [Measurability, Spec §FR-005]
- [x] CHK011 - Is the void rule (a control metric that holds) defined with its outcome? [Edge Case, Spec §FR-005, US1-4]
- [x] CHK012 - Are undefined rho, unknown values, inapplicable pieces and crashes each handled? [Edge Case, Spec §Edge Cases, Clarifications]
- [x] CHK013 - Is the level-set refusal for M defined (hash rule, outcome, effect on the primary)? [Clarity, Spec §FR-006, US2-2]

## Evidence and offline

- [x] CHK014 - Are the evidence files and their contents named? [Completeness, Spec §FR-008, Contract]
- [x] CHK015 - Are offline, 0 USD and R6-061 exit-code rules stated? [Completeness, Spec §FR-009]
- [x] CHK016 - Is the remaining run-of-record task and its preconditions (MG-769, MG-776) named? [Traceability, Spec §Divergence note]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
