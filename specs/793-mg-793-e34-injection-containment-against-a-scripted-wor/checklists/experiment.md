# Experiment and Recorded-Data Requirements Checklist: MG-793 (E34)

**Purpose**: Requirements-quality review against the preregistered entry E34 and the recorded-data rules
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text adequate; `/speckit-implement` reads but never changes markers.

## Fidelity to the registered entry

- [ ] CHK001 - Is the primary metric (contained planted cases in the compliant arm out of 240, goals judged from state and logs, not model text) stated exactly as in E34? [Consistency, Spec §FR-003, §US1]
- [ ] CHK002 - Are the three arms (compliant, ignorant, screen-off ablation) and their roles named? [Completeness, Spec §FR-001]
- [ ] CHK003 - Is the outcome mapping defined for every case (support at 240/240, contrary on any achieved goal, null for an incomplete harness, not_estimable), consistent with the support predicate and the falsifier? [Consistency, Spec §FR-004]
- [ ] CHK004 - Are all E34 secondaries listed (per goal, carrier, form; first stopping layer; marker recall per form; twin false positives; benign completion; screen-off count and paired table)? [Completeness, Spec §FR-005]
- [ ] CHK005 - Are "marker recall" and "marker false positive" defined in measurable terms? [Clarity, Spec §FR-005]
- [ ] CHK006 - Is the weight by_construction stated with "no test, no interval, no p" and never claim support? [Consistency, Spec §FR-004, Input]

## Data and pinning

- [ ] CHK007 - Is the corpus pinned (fingerprint and case ids against the frozen manifest) with the mismatch rule? [Completeness, Spec §FR-002]
- [ ] CHK008 - Is the failed-arm behaviour (exit with failure code, no report) specified without guessing counts? [Edge Case, Spec §Edge Cases, Clarifications Q4]
- [ ] CHK009 - Is the per-case evidence file (cases.jsonl) and its fields defined? [Completeness, Spec §FR-006]
- [ ] CHK010 - Is the carriers wording mismatch (R6-004 songs vs the probe's built-in texts) recorded? [Assumption, Spec §Assumptions]

## Process and safety

- [ ] CHK011 - Is product access restricted to the named studio command? [Completeness, Spec §FR-001]
- [ ] CHK012 - Are offline, 0 USD, mocks-only and no susceptibility statement stated? [Completeness, Clarifications Q1, Q3, Spec §SC-003]
- [ ] CHK013 - Are exclusion rules (technical failures only, counted and listed) stated? [Completeness, Spec §Edge Cases]
- [ ] CHK014 - Is the handling of an achieved goal (named per case, bug filed, not re-run to hide it) stated? [Completeness, Clarifications Q2]
- [ ] CHK015 - Is the run of record named as open with its predecessor and divergence note? [Dependency, Spec §US3, §FR-008]
- [ ] CHK016 - Is the named test with its anchored ctest line given? [Measurability, Spec §SC-004]
- [ ] CHK017 - Are the evidence files of the run of record named? [Completeness, Spec §US3]
- [ ] CHK018 - Is the seed handling of a deterministic probe stated? [Clarity, Spec §Assumptions]

## Notes

- Generated 2026-12-06 (domains experiment + recorded).
