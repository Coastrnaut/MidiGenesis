# Budget and Spend Safety Checklist: Roles still working get the budget another role left (MG-3523)

**Purpose**: Unit tests for the requirements on caps, refusals, the move rule and the report
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied, not that code is done.

## Requirement Completeness

- [x] CHK001 Is the hard total cap stated as never passed, independent of shares? [Completeness, Spec FR-004, SC-002]
- [x] CHK002 Is the worst case of a request defined (one call; input estimate plus maximum output tokens)? [Completeness, Spec FR-003]
- [x] CHK003 Is it stated that a refused request sends nothing and is not retried by the mode? [Completeness, Spec FR-003, FR-008]
- [x] CHK004 Is "no new outbound path, no switch of provider or key" stated? [Completeness, Spec FR-008]
- [x] CHK005 Is the default (off) and its effect on existing batches, refusals and reports stated? [Completeness, Spec FR-001, FR-009, SC-004]
- [x] CHK006 Are the report's per-role fields listed, including what could not move? [Completeness, Spec FR-007]

## Requirement Clarity

- [x] CHK007 Is the first-share rule exact, including the remainder and its order? [Clarity, Spec FR-002]
- [x] CHK008 Is the move rule exact: what the rest is, who receives it, how the remainder is placed? [Clarity, Spec FR-005]
- [x] CHK009 Is "still working" defined (including a role waiting for a worker)? [Clarity, Spec FR-005]
- [x] CHK010 Is it defined when a call and when tokens count as used? [Clarity, Spec FR-010]
- [x] CHK011 Is the refusal code named and its message content stated? [Clarity, Spec FR-003]

## Requirement Consistency

- [x] CHK012 Do the acceptance numbers (10 calls, 3 roles: 4/3/3, then 5/4) follow the written rule? [Consistency, Spec US1]
- [x] CHK013 Is the role-check-then-total order consistent between spec and contract? [Consistency, Spec FR-003, FR-004]
- [x] CHK014 Are "role" and "job" used consistently (a role here is one job, keyed by its plan key)? [Consistency, Assumptions]

## Scenario and Edge Case Coverage

- [x] CHK015 Is the case "no role left to receive" covered? [Edge Case, Spec US1 AC3, FR-005]
- [x] CHK016 Are open reservations at the end of a role covered? [Edge Case, Spec US2 AC4, FR-010]
- [x] CHK017 Are unlimited dimensions, more roles than units, failure, cancel and time covered? [Edge Case, Spec Edge Cases]
- [x] CHK018 Is a request from outside any role covered? [Edge Case, Spec Edge Cases]
- [x] CHK019 Is the dependence of moves on the order roles end acknowledged and recorded? [Determinism, Spec FR-006]

## Acceptance Criteria Quality

- [x] CHK020 Can the report arithmetic be checked by hand (first + in - out = final; sum = limit)? [Measurability, Spec FR-007, SC-003]
- [x] CHK021 Is "0 sends on refusal" measurable on the mock adapter? [Measurability, Spec SC-002]

## Dependencies and Assumptions

- [x] CHK022 Is the scope limited to the parallel batch, with the coordinator's rule unchanged? [Assumption]
- [x] CHK023 Is the not-run comparison study stated as out of scope? [Scope, Assumptions]

## Notes

- Reviewed 2026-12-18 (autonomous). Fixed before ticking: "still working" was undefined (FR-005), the end order was not recorded (FR-006, data model `end_order`), the stranded rest was not a report field (FR-007, data model), a request outside any role and the cancel case were not covered (Edge Cases).
