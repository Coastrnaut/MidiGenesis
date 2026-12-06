# Experiment and Recorded-Data Requirements Checklist: MG-804 (E48)

**Purpose**: Requirements-quality review against the preregistered entry E48 and the recorded-data rules
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text adequate; `/speckit-implement` reads but never changes markers.

## Fidelity to the registered entry

- [x] CHK001 - Is the primary metric (checker recall of contradicted-or-unsupported statements on the frozen R6-211 set, with the false-flag rate on supported ones) stated as in E48? [Consistency, Spec §FR-002]
- [x] CHK002 - Is it stated that stage 1 is a census with no interval and no p (weight check, no family)? [Clarity, Spec §FR-002, §FR-003]
- [x] CHK003 - Are the pass thresholds (recall >= 0.9, false-flag rate <= 0.02) and the outcome mapping defined, including not_estimable? [Completeness, Spec §FR-003]
- [x] CHK004 - Is the stage-2 gate (described only when stage 1 passes) stated with what is reported when it fails? [Completeness, Clarifications Q1, Spec §US2]
- [x] CHK005 - Are all E48 secondaries listed (false-flag count, splitter recall with n, stored rate with n, per-arm rates, not-checkable share, flip-without-local-change rate, repeat identity)? [Completeness, Spec §FR-004, §FR-005]
- [x] CHK006 - Is the consistency unit (24 songs x 10 seed pairs, unit song, 5 seeds) defined? [Clarity, Spec §US3]
- [x] CHK007 - Is the treatment of not-checkable statements (own share, excluded from the primary denominator) consistent across FR-002 and the clarifications? [Consistency, Clarifications Q4]
- [x] CHK008 - Is the statement-level verdict rule for a statement split into several parts or dropped defined? [Edge Case, Spec §Edge Cases]

## Data and pinning

- [x] CHK009 - Is the R6-211 set named with its verification against the manifest and the behaviour on a mismatch? [Completeness, Spec §Edge Cases]
- [x] CHK010 - Is the stored arm's source (R6-160 subset through the R6-220 loader) and its n stated, and is its absence handled? [Completeness, Spec §Edge Cases, Clarifications Q2]
- [x] CHK011 - Are the mock arms (faithful and planted) and the critic text arm defined well enough to reproduce? [Clarity, Spec §FR-004]
- [x] CHK012 - Is the unit of analysis stated, and is the prompt's bootstrap wording reconciled with the registered analysis? [Consistency, Clarifications Q3]

## Process and safety

- [x] CHK013 - Is product access restricted to named studio commands? [Completeness, Spec §FR-001]
- [x] CHK014 - Are offline, 0 USD, no provider, recorded text only through the loader with model and date, and the mock's status stated? [Completeness, Clarifications Q5, Spec §SC-003]
- [x] CHK015 - Are exclusion rules (technical failures only, counted and listed) stated? [Completeness, Spec §Edge Cases]
- [x] CHK016 - Is the run of record named as open with its predecessor and divergence note? [Dependency, Spec §US4, §FR-007]
- [x] CHK017 - Is the holdout exclusion stated? [Assumption, Spec §Edge Cases]
- [x] CHK018 - Is the named test with its anchored ctest line given? [Measurability, Spec §SC-004]
- [x] CHK019 - Are the evidence files of the run of record named? [Completeness, Spec §US4]
- [x] CHK020 - Is privacy of recorded text addressed (no reply or prompt text copied into results)? [Gap]

## Notes

- Evaluated 2026-12-06. Fixed before ticking: CHK011 (FR-004 now defines the four stage-2 arms), CHK020 (Edge Cases:
  no recorded reply or prompt text in the run files); CHK002/CHK003 order corrected. 20/20 met.
