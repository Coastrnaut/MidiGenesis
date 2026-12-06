# Experiment and Recorded-Data Requirements Checklist: MG-809 (E52)

**Purpose**: Requirements-quality review against the preregistered entry E52 and the recorded-data rules
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text adequate; `/speckit-implement` reads but never changes markers.

## Fidelity to the registered entry

- [x] CHK001 - Is the primary metric (notes_only KK exact accuracy, K1 at 8 bars, n = 240) stated exactly as in E52, including which class is "clear"? [Consistency, Spec §FR-003]
- [x] CHK002 - Are the primary test (one-sided exact binomial against 0.90), the Wilson interval, the seed-cluster bootstrap (10,000, seed 20261203) and the definition of a seed cluster stated? [Completeness, Spec §FR-003]
- [x] CHK003 - Is the outcome mapping defined for every case (support, null, contrary, not_estimable), consistent with the support predicate and falsifier? [Consistency, Spec §FR-004, Clarifications]
- [x] CHK004 - Are all estimators of the entry named, including the Albrecht-Shanahan profile and the baseline, with how a refused estimator is handled? [Completeness, Spec §US2]
- [x] CHK005 - Are all E52 secondaries listed (per class/length accuracy, partial credit with weights, kappa pairs, chord-following, McNemar on two sets, shipped clear accuracy, length curve)? [Completeness, Spec §FR-005]
- [x] CHK006 - Is "raw p only, exactly one primary p" stated, with registry ids for the secondary p-values? [Clarity, Spec §FR-006]
- [x] CHK007 - Is the minimum detectable effect defined (power, alpha, unit)? [Measurability, Spec §FR-003]

## Data and pinning

- [x] CHK008 - Is the data named (R6-176 test split key passages and contradiction cases for the record, development split for tests) with the hash check? [Completeness, Spec §FR-002]
- [x] CHK009 - Is the correctness rule for tied and null estimates defined? [Clarity, Spec §Edge Cases]
- [x] CHK010 - Is the product input per passage (MGL or SMF) and its effect on the shipped mode specified? [Edge Case, Spec §Edge Cases]
- [x] CHK011 - Are the modal and relative-pair classes' scoring and exclusion from the primary stated? [Clarity, Clarifications Q1-Q2]
- [x] CHK012 - Are the preregistration mismatches (contradiction count and distances, AS profile) recorded without editing the entry? [Assumption, Spec §Assumptions]

## Process and safety

- [x] CHK013 - Is the product access restricted to the named studio command? [Completeness, Spec §FR-001]
- [x] CHK014 - Are offline, 0 USD, no provider and no recorded LLM data stated? [Completeness, Clarifications Q4, Spec §SC-003]
- [x] CHK015 - Are exclusion rules (technical failures only, counted and listed) stated? [Completeness, Spec §Edge Cases]
- [x] CHK016 - Is the run of record named as open with its predecessors and divergence note? [Dependency, Spec §US3, §FR-008]
- [x] CHK017 - Is the holdout exclusion stated? [Assumption, Spec §Edge Cases]
- [x] CHK018 - Is the MG-721 fallback (stats.py API, local exact binomial and kappa, deviation if they differ) documented? [Assumption, Spec §Assumptions]
- [x] CHK019 - Is the named test with its anchored ctest line given? [Measurability, Spec §SC-004]
- [x] CHK020 - Are the evidence files of the run of record named? [Completeness, Spec §US3]

## Notes

- Generated 2026-12-06 (domains experiment + recorded). Evaluated the same day. Fixed before ticking: CHK001 (K1
  named as the clear diatonic class), CHK002 (seed cluster defined in FR-003), CHK007 (MDE unit and power stated),
  CHK020 (run-of-record files named in US3). 20/20 met.
