# Range Gate Requirements Quality Checklist: v4 target check range gate is parent-relative

**Purpose**: Unit tests for the requirements of the parent-relative range gate (completeness, clarity, consistency)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied, not that code is done. Reviewed in
the autonomous run at the lead's request (CLAUDE.md "Review checklists before implement"); the spec was fixed where an
item failed (SC-002 scope with MG-3722, FR-009 code and schema).

## Requirement Completeness

- [x] CHK001 - Are both refusal conditions (more notes, wider margin) stated as separate requirements? [Completeness, Spec §FR-002, §FR-003]
- [x] CHK002 - Is the pass condition stated explicitly for inherited faults? [Completeness, Spec §FR-004]
- [x] CHK003 - Is the content of a failing row's detail specified? [Completeness, Spec §FR-005]
- [x] CHK004 - Are the rows that must stay absolute (v1 row, `target score`, faults list) enumerated? [Completeness, Spec §FR-006]
- [x] CHK005 - Is the §9 harness entry (`editGates`) covered, not only the CLI check? [Completeness, Spec §FR-008]
- [x] CHK006 - Is the gate code and report schema id stated as unchanged? [Completeness, Spec §FR-009]

## Requirement Clarity

- [x] CHK007 - Is "lane" defined, including tracks that share a name? [Clarity, Spec §FR-001, Clarifications]
- [x] CHK008 - Is "margin" defined in semitones for notes on either side of the range? [Clarity, Spec §FR-003]
- [x] CHK009 - Is "a lane absent from the parent" given a defined count? [Clarity, Spec §FR-002]
- [x] CHK010 - Is it clear that notes, not (lane, bar) cells, are compared? [Clarity, Spec §FR-002; plan research R2]

## Requirement Consistency

- [x] CHK011 - Is AC-4 (scores identical) consistent with MG-3722 moving bounds on the same branch? [Consistency, Spec §SC-002]
- [x] CHK012 - Is FR-007 (no score change) consistent with the gate row being the only change? [Consistency, Spec §FR-006, §FR-007]
- [x] CHK013 - Do the acceptance scenarios match AC-1..AC-3 of the ledger one to one? [Consistency, Spec §User Story 1]

## Scenario and Edge Case Coverage

- [x] CHK014 - Is the case of a fault removed by the edit addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is the case of a fault moved inward plus a new fault in the same lane addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Is the unconfigured range family (not_measured) addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Are drum lanes explicitly excluded? [Coverage, Spec §Edge Cases]
- [x] CHK018 - Is a fault moved to another note or side with equal size addressed? [Edge Case, Spec §Edge Cases, Clarifications]

## Acceptance Criteria Quality

- [x] CHK019 - Can SC-001 be checked by a named test with planted songs? [Measurability, Spec §SC-001]
- [x] CHK020 - Is the evidence for SC-002/SC-003 named (rerun record path)? [Measurability, Spec §Assumptions]

## Dependencies and Assumptions

- [x] CHK021 - Is the dependency on MG-3722's bounds stated as independent of this rule? [Assumption, Spec §Assumptions]
- [x] CHK022 - Are offline, deterministic and Qt-free constraints stated? [Assumption, Spec §Assumptions]
