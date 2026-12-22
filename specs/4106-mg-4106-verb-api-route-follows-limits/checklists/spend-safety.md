# Spend-safety Requirements Checklist: The Claude API verb route follows the limits (MG-4106)

**Purpose**: Unit tests for the requirements of MG-4106
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the item; it does not mean the code is done.

## Completeness

- [ ] CHK001 Is every value the session is built from listed (cap, each price field, output limit, model)? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK002 Is what happens to an old preview's send specified? [Coverage, Spec §US2 scenario 2, FR-003]
- [ ] CHK003 Is a send running at the change specified, without a resend? [Edge Case, Spec §Edge Cases, Clarifications]

## Clarity and consistency

- [ ] CHK004 Is "unrelated change" given examples that the spec excludes from the rebuild? [Clarity, Spec §FR-004, US1 scenario 2]
- [ ] CHK005 Is the song excluded consistently with per-song consent? [Consistency, Spec §Clarifications, Edge Cases]
- [ ] CHK006 Is the network rule of MG-4071 kept consistent with the new rule? [Consistency, Spec §Edge Cases]

## Measurability and scope

- [ ] CHK007 Are the success criteria counted (4 of 4 kinds, 1 of 1, 0 provider calls)? [Measurability, Spec §SC-001..SC-003]
- [ ] CHK008 Is the planted fault named (today's early return)? [Measurability, Spec §FR-005, SC-004]
- [ ] CHK009 Is it stated which part is not exercised end to end (the window-level send without a key)? [Assumption, Spec §Assumptions]

## Notes

- Reviewed item by item before tasks.
