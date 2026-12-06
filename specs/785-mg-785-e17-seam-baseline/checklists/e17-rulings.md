# E17 Rulings Requirements Quality Checklist: E17 seam baseline (MG-785)

**Purpose**: Unit tests for the requirements of the E17 analysis: statistics, rulings, refusals, the no-measure rule
and test evidence.
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is the primary's unit, numerator, denominator and seed aggregation stated? [Completeness, Spec §FR-004, US1-1]
- [x] CHK002 Are the support, null and contrary rules all stated, with the single-primary-p limit? [Completeness, Spec §Clarifications, FR-004]
- [x] CHK003 Are the bootstrap settings (resamples, seed, level, resampled unit) stated for the primary and the exploratory secondary? [Completeness, Spec §FR-004, US3-3]
- [x] CHK004 Is the registered MDE stated for the primary? [Completeness, Spec §FR-004]
- [x] CHK005 Are the bounds (worst and best case) defined concretely? [Completeness, Spec §FR-005]
- [x] CHK006 Is the signed density step defined with its unit and its source data? [Completeness, Spec §FR-007]
- [x] CHK007 Is the set of within-section metrics for the TOST defined? [Completeness, Spec §FR-007]
- [x] CHK008 Are the M4a assertions and the note-identity rule both stated with their effect (refuse vs void)? [Completeness, Spec §FR-002, FR-003]

## Requirement Clarity

- [x] CHK009 Is "undefined" defined (subtype null) and its treatment (0, kept) unambiguous? [Clarity, Spec §FR-004, US1-1]
- [x] CHK010 Is the definability trigger quantified (CI excludes 0 or |shift| > 0.10) with its consequence? [Clarity, Spec §US2-1]
- [x] CHK011 Is the related-by-construction sensitivity row named with its exact song pairs? [Clarity, Spec §US2-5, FR-006]
- [x] CHK012 Is the exploratory DiD formula and its metric list stated, with "no p-value"? [Clarity, Spec §US3-3]
- [x] CHK013 Is the variant set hash and its location stated, with mismatch and missing-folder behaviour? [Clarity, Spec §US3-3, FR-010, Edge Cases]

## Requirement Consistency

- [x] CHK014 Are the Holm statements (M6) consistent with the runner recording raw p only? [Consistency, Spec §FR-007, Assumptions]
- [x] CHK015 Is the MG-766 by_construction rule consistent between US2-3, FR-008 and the exploratory labels? [Consistency]
- [x] CHK016 Are the closing metrics excluded from E17 metrics consistently in US3-1 and FR-007? [Consistency]

## Refusals and Edge Cases

- [x] CHK017 Are refusals defined for a missing route, a missing `sep/1`, wrong seeds and missing assertions, each with a reason code? [Coverage, Spec §FR-009, FR-011, FR-002, Edge Cases]
- [x] CHK018 Is technical exclusion (crash, timeout) handled without metric-based exclusion, including failed seeds? [Edge Case, Spec §Edge Cases, Clarifications]
- [x] CHK019 Is the n = 10 fallback explicitly outside the analysis' own choice? [Coverage, Spec §US2-4]

## No-Measure Rule, Privacy and Evidence

- [x] CHK020 Is the rule "no seam or analyze call on MG-760/MG-766 output during the pre-build" stated with how it is met? [Coverage, Spec §US4, SC-003]
- [x] CHK021 Are offline, 0 USD, no provider, no resend and relative-path outputs stated? [Non-Functional, Spec §FR-014, Assumptions]
- [x] CHK022 Is the evidence log named (the `research.r6_e17` CTest log) and is the open run-of-record task with its three blockers required? [Traceability, Spec §Assumptions, FR-013, SC-004]
- [x] CHK023 Are acceptance criteria measurable (planted cases, 1e-9 agreement)? [Measurability, Spec §SC-001]

## Notes

- `/speckit-implement` reads this checklist's state; it never changes the markers.
