# Editing-correctness Requirements Checklist: Active track kept after an edit (MG-4126)

**Purpose**: Unit tests for the requirements of MG-4126
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the item; it does not mean the code is done.

## Completeness

- [ ] CHK001 Are all three triggers (an edit, Undo, Redo) covered by a requirement? [Completeness, Spec §FR-001, US2]
- [ ] CHK002 Is the draw case (where the music lands) stated, not only which track is shown active? [Completeness, Spec §US1, SC-001]
- [ ] CHK003 Are both song kinds (classic, song folder) required? [Coverage, Spec §FR-004]

## Clarity and consistency

- [ ] CHK004 Is "the person's active track" defined? [Clarity, Spec §Clarifications]
- [ ] CHK005 Is it stated that colours, visibility and order still come from the Track manager? [Consistency, Spec §FR-002]
- [ ] CHK006 Is the restored-view behaviour kept consistent with the new rule? [Consistency, Spec §FR-004, Edge Cases]

## Edge cases and measurability

- [ ] CHK007 Are a deleted and a hidden active track both specified, with "never none while a visible track exists"? [Edge Case, Spec §FR-003]
- [ ] CHK008 Are the success criteria counted (notes per track, steps kept, cases)? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK009 Is a planted fault named? [Measurability, Spec §FR-005, SC-005]
- [ ] CHK010 Is the out-of-scope part (editor windows) named? [Scope, Spec §Edge Cases]

## Notes

- Reviewed item by item before tasks; see the notes after review.
