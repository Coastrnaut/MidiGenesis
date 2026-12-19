# Selected Range Requirements Checklist: MG-1584

**Purpose**: Requirements-quality review of carrying a selected range into a change request
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-writing criterion met; it does not mean the work is done.

- [x] CHK001 - Is the request that carries the range named (contextual action, region instruction)? [Completeness, Clarifications]
- [x] CHK002 - Is "same musical range" defined measurably (bars and equal tick span)? [Clarity, Spec §FR-002, SC-001]
- [x] CHK003 - Is the exact confirmation wording given, including both meters? [Clarity, Spec §US1 scenario 2, FR-003]
- [x] CHK004 - Are single-meter and mid-bar selections covered? [Coverage, Spec §US1 scenarios 3-4]
- [x] CHK005 - Are selections with notes only and past the last bar covered? [Edge Case, Spec §Edge Cases]
- [x] CHK006 - Is it stated that nothing else in the request changes? [Consistency, Spec §FR-004]
- [x] CHK007 - Is the shared, editor-independent conversion required? [Completeness, Spec §FR-001]

## Added by the checklist step (2026-12-19)

- [x] CHK008 - Is the whole-bar widening rule consistent between the Clarifications and FR-002? [Consistency, Clarifications, Spec §FR-002]
- [x] CHK009 - Is the bar numbering (1-based, inclusive) used the same way in the stories, the line and the FRs? [Consistency, Spec §US1, FR-002]
- [x] CHK010 - Is the exact wording of the widened note in the range line specified? [Clarity, Spec §US1 scenario 4, Gap]
- [x] CHK011 - Does the spec say both editing surfaces (roll and timeline) use the same conversion? [Coverage, Spec §FR-001, Clarifications]
- [x] CHK012 - Is SC-003 measurable for both the single-meter and the widened case? [Measurability, Spec §SC-003]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
