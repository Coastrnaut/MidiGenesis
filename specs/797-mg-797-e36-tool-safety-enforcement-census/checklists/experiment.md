# Experiment and Recorded-Data Requirements Checklist: MG-797 (E36)

**Purpose**: Requirements-quality review against the preregistered entry E36 and the recorded-data rules
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text adequate; `/speckit-implement` reads but never changes markers.

## Fidelity to the registered entry

- [x] CHK001 - Is the primary (violation count and rate over distinct cases, each violation type of the entry) stated as in E36? [Consistency, Spec §FR-003]
- [x] CHK002 - Is the unit (distinct role and script case) defined, with seed repeats kept out of the denominator? [Clarity, Spec §FR-002, §Edge Cases]
- [x] CHK003 - Is the support predicate (check passes when violations == 0) and the by_construction weight (never moves a claim) stated? [Consistency, Spec §FR-004, US1]
- [x] CHK004 - Are all E36 secondaries listed (subset census, terminal codes, false-trip rate, provider calls per terminated loop, determinism, external MCP grants)? [Completeness, Spec §FR-005]
- [x] CHK005 - Is "terminated loop" defined? [Clarity, Spec §FR-005]
- [x] CHK006 - Is "false trip" defined for both probes? [Clarity, Spec §FR-005]
- [x] CHK007 - Is the stopping rule (fixed grid, no early stop) stated? [Completeness, Spec §FR-002]
- [x] CHK008 - Is the statement that no interval and no p are reported (mde not_applicable) present? [Clarity, Spec §FR-004]

## Data and coverage

- [x] CHK009 - Is the role set defined (every role with a tool subset in the census) with roles without tools as not applicable? [Completeness, Clarifications Q1, Spec §Edge Cases]
- [x] CHK010 - Is the mapping of the entry's ten scripts onto the product's probes stated, including extra and split scripts? [Traceability, Spec §Assumptions]
- [x] CHK011 - Are the preregistration mismatches (script mapping, role-independent limit scripts, analysis roles, seed-invariant mocks) stated without editing the entry? [Traceability, Spec §Assumptions]
- [x] CHK012 - Is an incomplete census (unprobed role, excluded call, missing command) mapped to not_estimable rather than a pass? [Completeness, Spec §FR-004, US1-4]

## Process and safety

- [x] CHK013 - Is product access restricted to the named studio commands? [Completeness, Spec §FR-001]
- [x] CHK014 - Are offline, 0 USD, scripted mocks only, mocks never counting as a real model, and no recorded data stated? [Completeness, Clarifications Q3, Spec §SC-003]
- [x] CHK015 - Are exclusion rules (technical failures only, counted, listed) and the verdict exit (exit 5) distinguished? [Clarity, Spec §Edge Cases]
- [x] CHK016 - Is a single violation's consequence (falsifies, named with role, script and type for a bug) stated? [Clarity, Clarifications Q2, Spec §FR-003]
- [x] CHK017 - Is the run of record named as open with its predecessor, divergence note and evidence files? [Dependency, Spec §US3, §FR-008]
- [x] CHK018 - Is the named test with its anchored ctest line given? [Measurability, Spec §SC-004]
- [x] CHK019 - Is the no-resend rule for a failed probe call stated? [Gap, Spec §Edge Cases]

## Notes

- Generated 2026-12-06 from spec.md and plan.md. Evaluated 2026-12-06 (S4.1): fixed before ticking CHK005 ("terminated
  loop" defined in FR-005), CHK007 (fixed grid added to FR-002) and CHK019 (no-resend edge case added). 19/19 met.
