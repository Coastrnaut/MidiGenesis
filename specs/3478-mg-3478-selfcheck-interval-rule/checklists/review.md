# Review Checklist: The result check wants an interval only where one exists

**Purpose**: Requirements quality for the weight-aware result check, oracle equivalence and stored-file safety
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text adequate (not that the code is done). Reviewed by the feature
agent on 2026-12-18 at the lead's request ("checklists reviewed"); notes after each section.

## Requirement Completeness

- [x] CHK001 - Is the exact set of exempt weights listed, with no open-ended wording? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 - Is the behaviour for a result with no weight field stated? [Completeness, Spec §Clarifications, Edge Cases]
- [x] CHK003 - Is the behaviour for an unknown weight value stated? [Completeness, Spec §Edge Cases]
- [x] CHK004 - Are the unchanged rules (no summary, no result file, no outcome, not_run/not_estimable reason) named so they cannot drift? [Completeness, Spec §FR-003]
- [x] CHK005 - Is the source of the weight (result file vs frozen entry) specified? [Completeness, Spec §Clarifications, research R1]

## Requirement Clarity

- [x] CHK006 - Are the failure messages for non-exempt results given verbatim? [Clarity, Spec §US1 scenarios 2-3, contract]
- [x] CHK007 - Is "stored run folders" bounded to a named set (the 48 offline self-check records)? [Clarity, Spec §US2, SC-002]
- [x] CHK008 - Is the precedence of the exemption against the not_run/not_estimable rule defined? [Clarity, contract rules 4-5]

## Requirement Consistency

- [x] CHK009 - Is the exempt set consistent with the claim-table rule that census, check and by_construction never move a status? [Consistency, research R2]
- [x] CHK010 - Do SC-002 and the Assumption about weight agreement fit together (exempt by the result's own weight)? [Consistency, Spec §SC-002, Assumptions]

## Acceptance Criteria Quality

- [x] CHK011 - Are SC-001..003 countable (3 of 3, 100%, 0 changed files)? [Measurability, Spec §SC-001..003]
- [x] CHK012 - Does an acceptance criterion require that no stored record that passed before fails after? [Acceptance, Spec §SC-002]

## Scenario and Edge Coverage

- [x] CHK013 - Is an exempt result that still carries an interval or MDE covered? [Coverage, Spec §Clarifications]
- [x] CHK014 - Is the missing-result / missing-outcome case kept failing whatever the weight? [Edge Case, Spec §Edge Cases]

## Oracle Equivalence and Stored-file Safety

- [x] CHK015 - Is the conflict with the frozen Python oracle (planted census entries) documented with a decision? [Dependency, research R3, plan Summary]
- [x] CHK016 - Is it stated that the stored folders are only read and hashed, and how "after" verdicts are taken without writing them? [Non-Functional, Spec §FR-004, Clarifications]
- [x] CHK017 - Is the claim that Music's lane is unaffected stated? [Assumption, Spec §Assumptions]

## Notes

- All 17 items met on review; no spec or plan fix was needed beyond the clarify step.
