# Review Checklist: A song counts as model-written when every role that asks the model was answered

**Purpose**: Requirements quality for the flag rule, exemption safety, Q11 independence and versioning
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text adequate (not that the code is done). Reviewed by the feature
agent on 2026-12-18 at the lead's request ("checklists reviewed").

## Flag Rule

- [x] CHK001 - Is the true condition of the flag stated completely (at least one outcome, no fallback, model source, the exemption)? [Completeness, Spec §FR-002]
- [x] CHK002 - Is the empty-outcome case defined? [Edge Case, Spec §Edge Cases]
- [x] CHK003 - Is it stated that mocks never count? [Clarity, Spec §US1 scenario 3]
- [x] CHK004 - Are truncated, refused and empty answers each covered with role and reason named? [Coverage, Spec §FR-003, SC-002]

## Exemption Safety

- [x] CHK005 - Is the offline-by-design list named and bounded (one role today)? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is it stated that a listed role with calls or a fallback is judged like any other role? [Completeness, Spec §Clarifications, Edge Cases]
- [x] CHK007 - Is the list required to be in the result file? [Completeness, Spec §FR-001]
- [x] CHK008 - Is the evidence that the listed role has no provider path cited? [Assumption, Spec §Assumptions]

## Q11 Independence

- [x] CHK009 - Is Q11 required to recompute the verdict rather than trust the flag? [Clarity, Spec §FR-005]
- [x] CHK010 - Does Q11 read the list from the record instead of a shared constant? [Consistency, research R3, contract]
- [x] CHK011 - Is a disagreement between the flag and the outcomes a failure that names the role? [Coverage, Spec §US2 scenario 2]

## Versioning and Frozen Results

- [x] CHK012 - Is the version field named with its values and the meaning of its absence? [Clarity, Spec §FR-004, data-model]
- [x] CHK013 - Are the 12 existing Q11 cases required to keep their verdicts? [Acceptance, Spec §SC-003]
- [x] CHK014 - Is it stated that no stored result file is rewritten? [Non-Functional, Spec §FR-006, SC-004]
- [x] CHK015 - Is an unknown rule value handled? [Edge Case, contract]

## Notes

- 15 of 15 met on review; no spec or plan fix needed.
