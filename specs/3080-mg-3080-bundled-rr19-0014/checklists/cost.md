# Cost Review Checklist: MG-3080 honest cost cells in the audit export

**Purpose**: Requirements quality of the cost cells, ceilings, approvals, refusals and the no-call/no-saving rule
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are all three bases of a call cost (known, upper bound, unbounded) defined with the condition for each? [Completeness, Spec §FR-002, §FR-003]
- [x] CHK002 Is every field of the cost block listed, including the counts of ceilings used and unused? [Completeness, Spec §FR-001, Key Entities]
- [x] CHK003 Is the source of a defensible ceiling named, and are the rejected sources (preflight estimate, output limit, other calls) excluded explicitly? [Completeness, Spec §FR-003, Clarifications]
- [x] CHK004 Is the definition of an approval stated so it can be counted from the audit alone? [Completeness, Clarifications]

## Requirement Clarity

- [x] CHK005 Is "known cost" defined for mock, replay, priced-with-usage and failed calls without overlap? [Clarity, Spec §FR-002]
- [x] CHK006 Are the null reasons for cost per approval given as exact strings? [Clarity, Spec §FR-005, §FR-006]
- [x] CHK007 Is the precision of USD sums stated (no rounding, comparison tolerance)? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK008 Do the session upper bound rule and the per-approval upper bound rule agree when any call is unbounded? [Consistency, Spec §FR-004, §FR-006]
- [x] CHK009 Is the known-cost rule the same as the per-call usd already exported, so the two can never disagree? [Consistency, Spec §FR-002]

## Acceptance Criteria Quality

- [x] CHK010 Is each planted fault named and counted so its rejection can be measured? [Measurability, Spec §SC-002]
- [x] CHK011 Is the answer-key comparison expressed as a percentage of cells? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [x] CHK012 Are the refusals for a ceiling on an unknown seq, a repeated seq, a negative or non-number ceiling and too many entries specified with their exit code? [Coverage, Spec §FR-007, Edge Cases]
- [x] CHK013 Is the case of a ceiling on a call whose cost is known specified? [Edge Case, Spec Edge Cases]
- [x] CHK014 Is the empty audit specified? [Edge Case, Spec Edge Cases]

## Non-Functional

- [x] CHK015 Is "no provider call, no spend, no saving field, file bytes unchanged" stated as one testable requirement? [Non-Functional, Spec §FR-008, §SC-003, §SC-004]
- [x] CHK016 Is it stated why the export does not read the budget journal itself (lock and side effect)? [Assumption, Spec Assumptions]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
