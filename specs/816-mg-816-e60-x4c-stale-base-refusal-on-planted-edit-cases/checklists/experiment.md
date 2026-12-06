# Experiment and Recorded-Data Requirements Checklist: E60

**Purpose**: requirements quality of MG-816 before tasks (audience: the autonomous feature agent and the lead at merge;
depth: merge gate; scope: this feature, out of scope per P2)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean the work is done.
`/speckit-implement` reads checklist state but does not modify markers.

## Preregistration fidelity

- [ ] CHK001 Is the entry named with its frozen sha256 and stated to run unchanged? [Traceability, Spec §Input]
- [ ] CHK002 Does plan.md `Registered analysis` copy E60's primary, secondaries, analysis plan, support predicate, stopping, exclusion rules and falsifier unchanged? [Consistency, Plan §Registered analysis]
- [ ] CHK003 Are all outcome classes defined with dispositions, including why `null` is not used and that `not_run` is a blocker? [Completeness, Spec §FR-006]
- [ ] CHK004 Is the primary rate stated as a documented design property and never as a measured false-refusal rate? [Clarity, Spec §FR-004]
- [ ] CHK005 Is every place where the build cannot do what the entry names (`studio do`, workspace creation) stated as a reported mismatch? [Consistency, Spec §Assumptions]

## Cases and measures

- [ ] CHK006 Are the case counts consistent with the entry (3 classes x 40 cases over 8 workspaces = 120)? [Consistency, Spec §FR-002]
- [ ] CHK007 Are the 8 workspaces named and is the order randomisation (seed, scope) defined? [Completeness, Spec §FR-002]
- [ ] CHK008 Are the three classes defined operationally (what makes a base stale, which note is edited)? [Clarity, Spec §FR-003]
- [ ] CHK009 Is "refused" and "committed" defined (exit code, envelope ok, error code)? [Measurability, Spec §FR-004]
- [ ] CHK010 Is the separation from E06 (locks and scope not repeated, locked notes never edited) stated? [Scope, Spec §Assumptions, Edge Cases]
- [ ] CHK011 Is the freeze of cases.json before the run defined with a check? [Traceability, Spec §FR-002]

## Failure handling

- [ ] CHK012 Are crash, timeout, failed import and too-few-notes cases each given a disposition? [Edge Case, Spec §Edge Cases, FR-007]
- [ ] CHK013 Is it stated that no exclusion depends on a metric value? [Consistency, Spec §FR-007]

## Recorded data

- [ ] CHK014 Is it stated whether any recorded LLM data is read (none for E60) and that the mock arm is a pipeline check? [Clarity, Clarifications]

## Evidence, constraints and acceptance

- [ ] CHK015 Are evidence file paths named, including the cases.json copy? [Traceability, Spec §FR-008]
- [ ] CHK016 Are exit codes bound to the R6-061 table with the verdict in result.outcome? [Consistency, Spec §FR-009]
- [ ] CHK017 Are offline and privacy constraints (no home path or machine name in evidence, temporary workspaces removed) stated? [Non-Functional, Spec §FR-009]
- [ ] CHK018 Is every acceptance scenario traceable to `research.r6_e60` and the dev runs labelled never of record? [Traceability, Spec §SC-004, Divergence note]
- [ ] CHK019 Is the Qt-free core constraint and the no-product-change boundary stated? [Constraint, Spec §Assumptions]
