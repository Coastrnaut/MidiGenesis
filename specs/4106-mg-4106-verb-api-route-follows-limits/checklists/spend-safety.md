# Spend-safety Requirements Checklist: The Claude API verb route follows the limits (MG-4106)

**Purpose**: Unit tests for the requirements of MG-4106
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the item; it does not mean the code is done.

## Completeness

- [x] CHK001 Is every value the session is built from listed (cap, each price field, output limit, model)? [Completeness, Spec §FR-001, Clarifications] Note: FR-001 and Clarification 1 list them.
- [x] CHK002 Is what happens to an old preview's send specified? [Coverage, Spec §US2 scenario 2, FR-003] Note: US2 scenario 2: refused route.api.retired.
- [x] CHK003 Is a send running at the change specified, without a resend? [Edge Case, Spec §Edge Cases, Clarifications] Note: Edge Cases and Clarification 4: cancelled by the retire, held, never resent.

## Clarity and consistency

- [x] CHK004 Is "unrelated change" given examples that the spec excludes from the rebuild? [Clarity, Spec §FR-004, US1 scenario 2] Note: US1 scenario 2 names streaming; the test adds timeout and the request budget.
- [x] CHK005 Is the song excluded consistently with per-song consent? [Consistency, Spec §Clarifications, Edge Cases] Note: Clarification 3 and Edge Cases.
- [x] CHK006 Is the network rule of MG-4071 kept consistent with the new rule? [Consistency, Spec §Edge Cases] Note: Edge Cases: MG-4071 and MG-4105 behaviour kept.

## Measurability and scope

- [x] CHK007 Are the success criteria counted (4 of 4 kinds, 1 of 1, 0 provider calls)? [Measurability, Spec §SC-001..SC-003] Note: SC-001..SC-003.
- [x] CHK008 Is the planted fault named (today's early return)? [Measurability, Spec §FR-005, SC-004] Note: FR-005, SC-004.
- [x] CHK009 Is it stated which part is not exercised end to end (the window-level send without a key)? [Assumption, Spec §Assumptions] Note: Assumptions.

## Notes

- Reviewed item by item before tasks: 9/9 met, no spec change needed.
