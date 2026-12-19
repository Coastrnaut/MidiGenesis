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

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
