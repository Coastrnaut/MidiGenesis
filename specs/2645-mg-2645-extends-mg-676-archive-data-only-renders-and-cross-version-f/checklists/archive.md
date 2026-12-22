# Archive check checklist: Check a song archive on any computer

**Purpose**: quality of the requirements on completeness, refusals and honesty
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means that the reviewer found the requirement good enough, not that code exists.

- [x] CHK001 Is it defined which files and versions must agree for a pass? [Completeness, Spec FR-006, FR-008]
- [x] CHK002 Is "another system" defined so that it can be decided, with the case of no recorded origin? [Clarity, Spec FR-003]
- [x] CHK003 Is it stated what the origin must not contain? [Privacy, Spec FR-002]
- [x] CHK004 Are damaged and too new archives separate cases with separate wording? [Consistency, Spec FR-004, FR-005]
- [x] CHK005 Is every kind of event that the loss list covers named? [Completeness, Spec FR-007]
- [x] CHK006 Is it stated which note differences between file and song are allowed? [Clarity, Spec FR-006]
- [x] CHK007 Is the result defined when a plan makes other music? [Coverage, Spec Story 4]
- [x] CHK008 Are archives without plain files and with more takes than plain files covered? [Edge Case, Spec Edge Cases]
- [x] CHK009 Is compatibility stated in both directions? [Compatibility, Spec FR-009]
- [x] CHK010 Is it stated what happens with temporary data after a failure? [Recovery, Spec Story 1]
- [x] CHK011 Can the claim "checked on another system" be shown by a repeatable run? [Measurability, Spec FR-010]

## Notes

- Reviewed 2026-12-21, item by item, against the spec. CHK001 (no sentence said when an archive passes), CHK005 (articulations,
  locks and others were not named) and CHK006 (allowed note differences were only "the listed ones") failed first; the words, FR-006 and FR-008 were changed
  and read again. The others held.
