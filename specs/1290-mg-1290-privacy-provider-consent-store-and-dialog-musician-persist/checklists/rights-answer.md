# Rights Answer Requirements Quality Checklist: MG-1290

**Purpose**: Unit tests for the rights-answer record and its separation from send consent
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Separation

- [x] CHK001 - Is it stated in both directions that rights answers and send consent never change each other? [Consistency, Spec §FR-003] — met: FR-003 names both directions
- [x] CHK002 - Is it stated that a stored answer does not change any send decision (MG-486, MG-2530, MG-3449)? [Clarity, Spec §FR-008, §Clarifications] — met: FR-008 last clause and the first clarification
- [x] CHK003 - Is the view's wording for "no record" defined so a send grant cannot read as a rights answer? [Clarity, Spec §FR-004, §FR-005] — met: FR-004 "not answered" and FR-005

## Persistence and identity

- [x] CHK004 - Are the identity fields of a rights answer (song, anchor, import source) and its uniqueness defined? [Completeness, Spec §FR-001, §Key Entities] — met: FR-001 "at most one per song and source"
- [x] CHK005 - Is the source of the import origin defined and protected from a flag? [Clarity, Spec §FR-002, §Clarifications] — met: FR-002 and the second clarification
- [x] CHK006 - Are replace, clear, edit and re-import behaviours defined? [Coverage, Spec §US1, §Edge Cases] — met: US1 scenario 2, FR-006 (clear), edge cases (edit, re-import)
- [x] CHK007 - Is the behaviour on a damaged or busy store defined (fail closed, reported)? [Edge Case, Spec §Edge Cases] — met: first edge case; FR-007 for the window (nothing is sent)

## Compatibility

- [x] CHK008 - Is byte-identity of an older store file stated and measurable? [Measurability, Spec §FR-008, §SC-004] — met: FR-008 and SC-004
- [x] CHK009 - Is the limit of an older build rewriting the file recorded? [Assumption, Plan §Complexity Tracking] — met: Assumptions, "Known limit"

## Tests and split

- [x] CHK010 - Are both planted faults named and tied to the named test? [Traceability, Spec §FR-010] — met: FR-010, the third plant for the window too
- [x] CHK011 - Is the dialog part (which dialog, what is kept, what happens when it can not be kept) defined with its own acceptance? [Scope, Spec §US3, §FR-007] — met: US3 and FR-007
- [x] CHK012 - Are offline, no-credential and no-registry constraints stated? [Constraint, Spec §FR-009] — met: FR-009

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
