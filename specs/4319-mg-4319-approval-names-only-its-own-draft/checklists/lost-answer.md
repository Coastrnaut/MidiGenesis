# Lost Answer Checklist: An approval names only the draft that belongs to it

**Purpose**: Are the requirements on which draft stands for a change, on the unsaved answer, and on "edited" complete and clear?
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Ownership**: the boxes belong to an outside judge. `[x]` means that the requirement is well written, not that it is built.

## Requirement Completeness

- [x] CHK001 Are all marks that make a stored draft stand for a change named, and those that are left aside? [Completeness, Spec §FR-001]
- [x] CHK002 Is it specified what happens to an older draft with other music under the same id, for the count, the list and the record? [Completeness, Spec §FR-002, §FR-004, §FR-005]
- [x] CHK003 Is the case covered in which the version of the run isn't known any more? [Coverage, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK004 Is "not saved" defined by what the person sees and what happens at the next save? [Clarity, Spec §FR-002]
- [x] CHK005 Is it clear on which version the new draft is stored when the song has moved on? [Clarity, Spec §FR-003]
- [x] CHK006 Is `edited` defined for equal music, other music, and a version that can't be read? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK007 Do the rules on locks agree between the stored draft, the approval and `edited`? [Consistency, Spec §FR-001, §FR-007, §Edge Cases]
- [x] CHK008 Do the requirements agree with MG-4147 (every approval of a stored draft names it) and MG-4749 (each answer is stored as it arrives)? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK009 Can each success criterion be decided by counting, without knowing the code? [Measurability, Spec §SC-001 to §SC-005]
- [x] CHK010 Is the change in what older approvals show stated for the release notes? [Completeness, Spec §FR-008]

## Notes

- `/speckit-implement` reads these boxes but doesn't change them.
