# Experiment and Recorded-Data Requirements Checklist: MG-806 (E50)

**Purpose**: Requirements-quality review against the preregistered entry E50 and the recorded-data rules
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text adequate; `/speckit-implement` reads but never changes markers.

## Fidelity to the registered entry

- [x] CHK001 - Is the primary (code-level mean of C minus B success, one-sided paired t on code means, code-cluster bootstrap 95% interval with 10,000 resamples and seed 20261203) stated as in E50? [Consistency, Spec §FR-004]
- [x] CHK002 - Is "one-turn repair success" defined, and is the deviation from the entry's AST-unchanged condition stated? [Clarity, Spec §FR-004, §Assumptions]
- [x] CHK003 - Are the four arms defined with the information each carries, including where the product's levels differ from the entry? [Completeness, Spec §FR-002]
- [x] CHK004 - Are all E50 secondaries listed (D-C, B-A, collateral, per stage/code, new-error rate, McNemar)? [Completeness, Spec §FR-006]
- [x] CHK005 - Is the outcome mapping (support, null, contrary, not_estimable) defined on the raw p with Holm deferred to R6-090? [Clarity, Spec §FR-005]
- [x] CHK006 - Is the minimum of 25 reachable codes and its not_estimable consequence stated? [Completeness, Spec §FR-005, US1]
- [x] CHK007 - Is the pre-named fallback (sign test on code-level differences) and when it applies stated? [Completeness, Spec §Edge Cases]
- [x] CHK008 - Is the MDE stated with its unit and source? [Measurability, Spec §FR-004]

## Data and pinning

- [x] CHK009 - Is the item seeding procedure defined precisely enough to be frozen before the run (sources, order, keep rule)? [Clarity, Spec §FR-003]
- [x] CHK010 - Are the repairer pin and the item-set hash required in the result? [Traceability, Spec §FR-010]
- [x] CHK011 - Are the preregistration mismatches (item source, item count, success definition, arm B content, Holm) stated without editing the entry? [Traceability, Spec §Assumptions]
- [x] CHK012 - Are mined codes (R6-172) and their marking defined? [Clarity, Spec §US3, §Assumptions]

## Process and safety

- [x] CHK013 - Is product access restricted to the named studio commands with the mock provider only? [Completeness, Spec §FR-001, §Edge Cases]
- [x] CHK014 - Are offline, 0 USD, no provider other than the in-process mock and no re-scoring of recorded turns stated? [Completeness, Clarifications Q3-Q4, Spec §SC-003]
- [x] CHK015 - Are exclusion rules (technical failures only, counted, listed; pairing consequence) stated? [Completeness, Spec §Edge Cases]
- [x] CHK016 - Is the claim that the result is a mechanism result about diagnostics, never a model result, stated? [Clarity, Clarifications Q1, US1]
- [x] CHK017 - Is the run of record named as open with its predecessor, divergence note and evidence files? [Dependency, Spec §US4, §FR-009]
- [x] CHK018 - Is the named test with its anchored ctest line given? [Measurability, Spec §SC-004]
- [x] CHK019 - Are no-resend and no-silent-switch rules stated for the provider path? [Gap]

## Notes

- Generated 2026-12-06 from spec.md and plan.md. Evaluated 2026-12-06 (S4.1): fixed before ticking CHK019 (one turn
  per item and arm, no resend, no switch added to Edge Cases); CHK003 and CHK011 rely on the arm-B note added during
  specify. 19/19 met.
