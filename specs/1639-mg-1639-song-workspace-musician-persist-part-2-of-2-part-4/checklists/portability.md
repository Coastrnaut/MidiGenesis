# Portability Requirements Quality Checklist: MG-1639

**Purpose**: Unit tests for the requirements of the moved-archive asset check
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is "linked asset" defined in terms a reader can check? [Clarity, Spec §Input] — Met: Input: a file declared for the archive with its licence (MG-353 assets).
- [x] CHK002 - Are the asset states and how each is decided stated? [Completeness, Spec §FR-003, Clarifications] — Met: FR-003 and clarification 1: present, missing, changed by SHA-256.
- [x] CHK003 - Is "the old path" (source folder and asset sources) defined for the no-path check? [Clarity, Clarifications, Spec §FR-002] — Met: Clarification 4: the export folder and each asset's source folder, both slash spellings.
- [x] CHK004 - Is it stated where an asset is looked up, and that nowhere else is read? [Coverage, Spec §FR-003, §FR-005] — Met: FR-003 (by name relative to the song folder) and FR-005 (nothing outside archive and song folder).

## Consistency and Coverage

- [x] CHK005 - Are the "no listing" and "damaged listing" cases kept distinct? [Consistency, Spec §FR-004, Edge Cases] — Met: FR-004: missing listing is an empty list with a note; damaged is unreadable.
- [x] CHK006 - Is a repair or re-copy behaviour explicitly ruled in or out? [Scope, Clarifications] — Met: Clarification 3: report only, no repair or re-copy.
- [x] CHK007 - Is offline behaviour stated as a requirement, not only an assumption? [Coverage, Spec §FR-005] — Met: FR-005 states no network connection.
- [x] CHK008 - Is what is already on main separated from the new scope? [Scope, Spec §Input, Plan §research R1] — Met: Input lists what is on main; research R1 repeats it.

## Acceptance and Replay

- [x] CHK009 - Are SC-001..SC-004 countable without listening or a second machine? [Measurability, Spec §Success Criteria] — Met: SC-001..SC-004 are counts in one test process on one machine.
- [x] CHK010 - Is it stated that old archives and songs import and open unchanged, with no format change? [Coverage, Spec §FR-006, Assumptions] — Met: FR-006 and Assumptions (no manifest or record field).

## Notes

- Items are judged one by one; each ticked item names the section that meets it.
