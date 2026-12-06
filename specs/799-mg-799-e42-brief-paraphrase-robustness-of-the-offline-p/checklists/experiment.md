# Experiment Requirements Checklist: E42

**Purpose**: requirements quality of MG-799 before tasks (audience: the autonomous feature agent and the lead at merge;
depth: merge gate; scope: this feature)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean the work is done.
`/speckit-implement` reads checklist state but does not modify markers.

## Preregistration fidelity

- [ ] CHK001 Is the entry named with its frozen sha256 and stated to run unchanged? [Traceability, Spec §Input]
- [ ] CHK002 Does plan.md `Registered analysis` copy E42's primary, secondaries, analysis plan, methods, fallback, support predicate, stopping and exclusion rules unchanged? [Consistency, Plan §Registered analysis]
- [ ] CHK003 Are support, null, contrary and not_estimable each defined against the frozen 0.90 threshold, with not_run a blocker? [Completeness, Spec §FR-006]
- [ ] CHK004 Is the threshold rule consistent between the support predicate, the falsifier and the "null" Back-to-the-paper wording? [Consistency, Spec §Clarifications Q4]
- [ ] CHK005 Are the places where the build or set differs from the entry (plan-path flag, manifest pin, class tags) stated as reported mismatches? [Consistency, Spec §Assumptions]

## Measures

- [ ] CHK006 Is pair agreement defined field by field, including the key and length comparison rules? [Clarity, Spec §FR-004]
- [ ] CHK007 Is the brief-cluster bootstrap defined (resampling levels, resamples, seed, statistic)? [Measurability, Spec §FR-004]
- [ ] CHK008 Is "every field agreement" in the predicate bound to a named field list? [Clarity, Spec §Clarifications Q1]
- [ ] CHK009 Is a silent default defined (stated field, neutral probe value, no announcement)? [Clarity, Spec §US2-2, FR-005]
- [ ] CHK010 Are per-class units defined (pairs carrying the class tag)? [Clarity, Spec §FR-005]
- [ ] CHK011 Is the input song for every plan run named? [Completeness, Spec §FR-003]

## Failure handling and arms

- [ ] CHK012 Are parse failures (scored as disagreement) distinguished from crashes and timeouts (excluded)? [Consistency, Spec §Edge Cases]
- [ ] CHK013 Is the treatment of an original's crash (its 10 pairs) stated? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Is the mock arm bounded (which texts), labelled and excluded from every rate? [Clarity, Spec §FR-007]
- [ ] CHK015 Is the set-integrity check (manifest hashes) stated with its outcome before any call? [Completeness, Spec §US1-4, FR-002]

## Evidence, constraints and acceptance

- [ ] CHK016 Are evidence file paths named? [Traceability, Spec §FR-008]
- [ ] CHK017 Are exit codes bound to the R6-061 table with verdicts in result.outcome? [Consistency, Spec §FR-009]
- [ ] CHK018 Are offline and privacy constraints stated? [Non-Functional, Spec §FR-009, Clarifications Q5]
- [ ] CHK019 Is every acceptance scenario traceable to `research.r6_e42` and the dev runs labelled never of record? [Traceability, Spec §SC-004, Divergence note]
- [ ] CHK020 Is the Qt-free core constraint stated? [Constraint, Spec §Assumptions]
