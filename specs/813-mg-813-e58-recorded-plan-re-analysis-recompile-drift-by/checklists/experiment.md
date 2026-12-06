# Experiment and Recorded-Data Requirements Checklist: E58

**Purpose**: requirements quality of MG-813 before tasks (audience: the autonomous feature agent and the lead at merge;
depth: merge gate; scope: this feature, out of scope per P2)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean the work is done.
`/speckit-implement` reads checklist state but does not modify markers.

## Preregistration fidelity

- [ ] CHK001 Is the entry named with its frozen sha256 and stated to run unchanged? [Traceability, Spec §Input]
- [ ] CHK002 Does plan.md `Registered analysis` copy E58's primary, secondaries, analysis plan, stopping and exclusion rules unchanged? [Consistency, Plan §Registered analysis]
- [ ] CHK003 Are all outcome classes defined with dispositions, including why `null` is not used and that `not_run` is a blocker? [Completeness, Spec §FR-008]
- [ ] CHK004 Is the `contrary` disposition consistent with the entry's "falsifier not applicable; unexplained mismatches are reported by plan"? [Conflict, Spec §FR-008]
- [ ] CHK005 Is every place where the build cannot do what the entry names (causes c and d, first differing event, loader path) stated as a reported mismatch rather than silently dropped? [Consistency, Spec §Assumptions]

## Measures

- [ ] CHK006 Is "unexplained" defined precisely, including how a cause applies to a plan (word match, string literals)? [Clarity, Spec §FR-003]
- [ ] CHK007 Is "uses a keyword" defined for the construct table, with the keyword source named? [Clarity, Spec §FR-005]
- [ ] CHK008 Are the three variance shares defined with their formulas (population variances, which grouping)? [Measurability, Spec §FR-007]
- [ ] CHK009 Is the adherence value defined (passed fields over fields with a verdict)? [Clarity, Spec §FR-007]
- [ ] CHK010 Are the five engine seeds identified concretely? [Completeness, Spec §FR-007]
- [ ] CHK011 Is handling of a metric that is null for some seed stated? [Edge Case, Spec §Edge Cases]

## Recorded data

- [ ] CHK012 Is the loader named as the only path to recorded data, with the sha256 check on plan files? [Traceability, Spec §FR-002]
- [ ] CHK013 Is the no-pooling rule for Claude and local cells stated for every table, with model/date labels? [Consistency, Spec §FR-002, US2]
- [ ] CHK014 Is the absent-sources case defined (outcome, listing, no synthesis)? [Edge Case, Spec §US1-4]
- [ ] CHK015 Is intention to treat stated for failed cells in the funnel, with the only exclusion named? [Completeness, Spec §FR-008]
- [ ] CHK016 Is the mock arm stated to be a pipeline check and no provider contacted? [Clarity, Clarifications Q4]

## Evidence, constraints and acceptance

- [ ] CHK017 Are evidence file paths named? [Traceability, Spec §FR-009]
- [ ] CHK018 Are exit codes bound to the R6-061 table with verdicts in result.outcome, and crash/timeout exclusions pre-declared? [Consistency, Spec §FR-010, Edge Cases]
- [ ] CHK019 Are offline and privacy constraints (no prompt or reply text, credentials or home path in evidence) stated? [Non-Functional, Spec §FR-010]
- [ ] CHK020 Is every acceptance scenario traceable to `research.r6_e58` and the dev runs labelled never of record? [Traceability, Spec §SC-004, Divergence note]
- [ ] CHK021 Is the Qt-free core constraint stated? [Constraint, Spec §Assumptions]
