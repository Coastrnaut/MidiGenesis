# Experiment and Recorded-Data Requirements Checklist: MG-801 (E44)

**Purpose**: Requirements-quality review against the preregistered entry E44 and the recorded-data rules
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text adequate; `/speckit-implement` reads but never changes markers.

## Fidelity to the registered entry

- [x] CHK001 - Is the primary (participation ratio of the Spearman matrix eigenvalues over untouched realisations) stated as in E44? [Consistency, Spec §FR-002]
- [x] CHK002 - Is the interval method stated fully (two-stage song-cluster percentile bootstrap, songs then realisations, 10,000 resamples, seed 20261203, 95%)? [Clarity, Spec §FR-002]
- [x] CHK003 - Is the falsifier (duplicated-metric control must reach |rho| = 1 and cluster, else void) stated with its tolerance? [Completeness, Spec §FR-003, US1-3]
- [x] CHK004 - Are all E44 secondaries listed (eigenvalue profile, components at 80% and 90%, clusters at |rho| >= 0.8 with membership, redundancy partners, cluster stability across seeds, recorded-plan stratum)? [Completeness, Spec §FR-005, §FR-006]
- [x] CHK005 - Is the column-shuffle null specified with its count, seed and reported quantities, and is it said to carry no test? [Clarity, Spec §FR-004]
- [x] CHK006 - Is the stopping rule (fixed corpus, no interim looks) stated? [Completeness, Spec §FR-001]
- [x] CHK007 - Is "untouched realisation" defined (no planted levels)? [Clarity, Spec §FR-001]
- [x] CHK008 - Is "Rand index" defined for the stability secondary? [Clarity, Spec §FR-005]
- [x] CHK009 - Is the outcome rule (descriptive support or not_estimable, no claim moved, mde not applicable) stated? [Completeness, Spec §FR-007]

## Data and pinning

- [x] CHK010 - Are the songs (24 R6-004 fixtures) and the seeds named, and is the fixture pinning by manifest hash stated? [Traceability, Spec §FR-001, §Assumptions]
- [x] CHK011 - Are the preregistration mismatches (no engine family, 117 of 124 metrics, null count and control choice, stratum without interval, fast ratio form) stated without editing the entry? [Traceability, Spec §Assumptions]
- [x] CHK012 - Is the exact-equality requirement for the faster bootstrap computation stated with a tolerance? [Measurability, Spec §FR-002]
- [x] CHK013 - Is the treatment of unknown and constant metrics defined (excluded above 20%, listed, never imputed)? [Coverage, Clarifications Q4, Spec §FR-002, US1-4]

## Recorded data

- [x] CHK014 - Is the recorded-plan stratum kept separate (never pooled) and labelled as plans X8 already analysed? [Consistency, Spec §US3, §FR-006]
- [x] CHK015 - Is the behaviour with absent corpus sources defined (stratum not_estimable with sources listed, primary unaffected)? [Edge Case, Spec §FR-006, SC-002]
- [x] CHK016 - Is it stated that recorded plans carry provider, model and date labels and that no new model call is made? [Completeness, Clarifications Q5, Spec §SC-003]

## Process and safety

- [x] CHK017 - Is product access restricted to the named studio command? [Completeness, Spec §FR-001]
- [x] CHK018 - Are exclusion rules (technical failures only, counted, listed, never resent, never value-based) stated? [Completeness, Spec §Edge Cases]
- [x] CHK019 - Is the run of record named as open with its predecessor, divergence note and evidence files? [Dependency, Spec §US4, §FR-010]
- [x] CHK020 - Is the named test with its anchored ctest line given? [Measurability, Spec §SC-004]

## Notes

- Generated 2026-12-06 from spec.md and plan.md. Evaluated 2026-12-06: fixed before ticking CHK006 (fixed corpus and
  no interim looks added to FR-001) and CHK008 (Rand index defined in FR-005). 20/20 met.
