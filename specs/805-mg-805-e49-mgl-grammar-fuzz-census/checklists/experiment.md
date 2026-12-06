# Experiment and Recorded-Data Requirements Checklist: MG-805 (E49)

**Purpose**: Requirements-quality review against the preregistered entry E49 and the recorded-data rules
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text adequate; `/speckit-implement` reads but never changes markers.

## Fidelity to the registered entry

- [ ] CHK001 - Is the primary metric (bounded-failure rate over arm 1-3 cases with the rule-of-three bound when no failure occurs) stated as in E49? [Consistency, Spec §FR-004]
- [ ] CHK002 - Is the support predicate (crashes, timeouts, rejected grammar sentences, non-idempotent formats all zero) stated with a mapping from every product finding kind? [Completeness, Spec §FR-003]
- [ ] CHK003 - Are all four arms with their case counts and the seed family specified? [Completeness, Spec §FR-002]
- [ ] CHK004 - Are all E49 secondaries listed, each either measured or named not_estimable with a reason? [Completeness, Spec §FR-006]
- [ ] CHK005 - Is the outcome mapping defined for every case (support, contrary, not_estimable), including why null is not used? [Clarity, Spec §FR-005]
- [ ] CHK006 - Is "no p, no interval, no test" consistent with weight check and family none? [Consistency, Spec §FR-004]
- [ ] CHK007 - Are the preregistration mismatches stated without editing the frozen entry? [Traceability, Spec §Assumptions]

## Data and pinning

- [ ] CHK008 - Are the seed documents (R6-004 songs, stored Round 5 MGL) named with their location? [Completeness, Spec §Assumptions]
- [ ] CHK009 - Is the case-count rule defined given that a call can return fewer cases than requested? [Clarity, Spec §Edge Cases]
- [ ] CHK010 - Is the stopping rule (fixed counts, incomplete never a pass) stated? [Completeness, Spec §Edge Cases]
- [ ] CHK011 - Is the time budget (entry 2 s vs the 10 s hard cap the CLI reports) stated? [Clarity, Spec §Edge Cases]

## Process and safety

- [ ] CHK012 - Is product access restricted to the named studio commands? [Completeness, Spec §FR-001]
- [ ] CHK013 - Are offline, 0 USD, no provider and the absence of recorded LLM data stated? [Completeness, Clarifications Q4, Spec §SC-003]
- [ ] CHK014 - Are exclusion rules (technical failures only, counted and listed; a case over budget is a finding) stated? [Consistency, Clarifications Q2, Spec §Edge Cases]
- [ ] CHK015 - Is the handling of product bugs found (reported with reproducing inputs, fixes separate) stated? [Completeness, Clarifications Q1]
- [ ] CHK016 - Is the run of record named as open with its predecessor and divergence note? [Dependency, Spec §US4, §FR-009]
- [ ] CHK017 - Is the holdout exclusion stated? [Assumption, Spec §Edge Cases]
- [ ] CHK018 - Is the named test with its anchored ctest line given? [Measurability, Spec §SC-004]
- [ ] CHK019 - Are the evidence files of the run of record named (result.md, counterexamples under results/E-49)? [Completeness, Spec §US4]
- [ ] CHK020 - Are the method notes that the runner writes to deviations.md enumerated? [Traceability, Spec §FR-007]

## Notes

- Generated 2026-12-06 from spec.md and plan.md; review follows (preamble S4.1).
