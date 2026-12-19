# Proposal Review Requirements Checklist: MG-1581

**Purpose**: Requirements-quality review of partial accept, scope confirmation and recorded choices
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-writing criterion met; it does not mean the work is done.

- [x] CHK001 - Is "clashing part" defined with one rule shared with the existing conflict check? [Clarity, Clarifications]
- [x] CHK002 - Is "pending and linked" defined (what is stored, what links it)? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK003 - Are the all-clash, no-clash and failed-revalidation outcomes defined? [Coverage, Spec §US1, Edge Cases]
- [x] CHK004 - Is "the same scope confirmation" defined measurably? [Measurability, Spec §SC-002, Clarifications]
- [x] CHK005 - Is the no-target toolbar case covered? [Edge Case, Spec §US2 scenario 2]
- [x] CHK006 - Is AC-4's reuse of passed features stated, with the test still required? [Traceability, Spec §FR-007]
- [x] CHK007 - Is "one cell" defined and the declined record's content listed? [Clarity, Clarifications, Spec §FR-006]
- [x] CHK008 - Are the refusal codes named (review.all_clash, review.unknown_edit, review.revalidate, stale)? [Completeness, Spec §FR-003, FR-006, Edge Cases]
- [x] CHK009 - Is who decided recorded for every choice (partial accept, declined edit, brief/plan)? [Consistency, Spec §FR-002, FR-006, SC-004]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
