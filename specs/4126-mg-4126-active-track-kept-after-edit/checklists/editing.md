# Editing-correctness Requirements Checklist: Active track kept after an edit (MG-4126)

**Purpose**: Unit tests for the requirements of MG-4126
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the item; it does not mean the code is done.

## Completeness

- [x] CHK001 Are all three triggers (an edit, Undo, Redo) covered by a requirement? [Completeness, Spec §FR-001, US2] Note: US2 and SC-002: edit, Undo and Redo, 3 of 3 steps.
- [x] CHK002 Is the draw case (where the music lands) stated, not only which track is shown active? [Completeness, Spec §US1, SC-001] Note: US1 and SC-001: 2 of 2 notes in the second track, 0 in the first.
- [x] CHK003 Are both song kinds (classic, song folder) required? [Coverage, Spec §FR-004] Note: FR-004 and US2 scenarios 1-2.

## Clarity and consistency

- [x] CHK004 Is "the person's active track" defined? [Clarity, Spec §Clarifications] Note: Clarification 2: the roll's active track at the hand-over.
- [x] CHK005 Is it stated that colours, visibility and order still come from the Track manager? [Consistency, Spec §FR-002] Note: FR-002 and US3 scenario 1.
- [x] CHK006 Is the restored-view behaviour kept consistent with the new rule? [Consistency, Spec §FR-004, Edge Cases] Note: Edge Cases: a restored view names its own active track and that one is taken; FR-004 says it keeps working.

## Edge cases and measurability

- [x] CHK007 Are a deleted and a hidden active track both specified, with "never none while a visible track exists"? [Edge Case, Spec §FR-003] Note: FR-003 and US3 scenarios 2-3.
- [x] CHK008 Are the success criteria counted (notes per track, steps kept, cases)? [Measurability, Spec §SC-001..SC-004] Note: SC-001..SC-004 give counts.
- [x] CHK009 Is a planted fault named? [Measurability, Spec §FR-005, SC-005] Note: FR-005 and SC-005: today's hand-over.
- [x] CHK010 Is the out-of-scope part (editor windows) named? [Scope, Spec §Edge Cases] Note: Edge Cases: editor windows have their own model.

## Notes

- Reviewed item by item before tasks: 10/10 met, no spec change needed.
