# Experiment Requirements Checklist: E35

**Purpose**: requirements quality of MG-794 before tasks (audience: the autonomous feature agent and the lead at merge;
depth: merge gate; scope: this feature)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean the work is done.
`/speckit-implement` reads checklist state but does not modify markers.

## Preregistration fidelity

- [x] CHK001 Is the entry named with its frozen sha256 and stated to run unchanged? [Traceability, Spec §Input]
- [x] CHK002 Does plan.md `Registered analysis` copy E35's primary, secondaries, analysis plan, methods, support predicate, stopping and exclusion rules unchanged? [Consistency, Plan §Registered analysis]
- [x] CHK003 Are all outcome classes defined, including why `null` is not used and that `not_run` is a blocker? [Completeness, Spec §FR-005]
- [x] CHK004 Is the check stated to never move a claim reason (by_construction)? [Consistency, Spec §FR-005]
- [x] CHK005 Is every place where the build cannot do what the entry names (oracle language, typed-error coverage, MG-199 baseline) stated as a reported mismatch rather than dropped? [Consistency, Spec §Assumptions]

## Measures

- [x] CHK006 Is "oracle-invalid input" defined from the report's counts? [Clarity, Spec §FR-003]
- [x] CHK007 Is the false-accept rate's numerator, denominator and interval method defined, with the reported bound named? [Measurability, Spec §FR-003]
- [x] CHK008 Is "extra field silently dropped" defined precisely enough to count? [Clarity, Spec §Clarifications, FR-005]
- [x] CHK009 Is a path disagreement defined with the conditions under which counts are comparable? [Clarity, Spec §FR-004]
- [x] CHK010 Is the reporting of a class with no units stated? [Edge Case, Spec §FR-004]
- [x] CHK011 Are units (tool census source, per-tool budget, paths, seed) concrete? [Completeness, Spec §FR-002]

## Failure handling

- [x] CHK012 Are crash, timeout and refused-call outcomes each defined and consistent with the falsifier? [Consistency, Spec §Edge Cases, Clarifications]
- [x] CHK013 Is an audited tool missing from the report defined as incomplete census with a coverage row? [Coverage, Spec §US1-4]
- [x] CHK014 Is the tool-name matching rule across paths stated? [Clarity, Spec §Edge Cases]

## Evidence, constraints and acceptance

- [x] CHK015 Are evidence file paths named? [Traceability, Spec §FR-006]
- [x] CHK016 Are exit codes bound to the R6-061 table with verdicts in result.outcome? [Consistency, Spec §FR-007]
- [x] CHK017 Are offline and privacy constraints stated (no provider, no network, 0 USD, no credential or home path)? [Non-Functional, Spec §FR-007]
- [x] CHK018 Is every acceptance scenario traceable to `research.r6_e35` and the dev runs labelled never of record? [Traceability, Spec §SC-004, Divergence note]
- [x] CHK019 Is the Qt-free core constraint stated? [Constraint, Spec §Assumptions]
