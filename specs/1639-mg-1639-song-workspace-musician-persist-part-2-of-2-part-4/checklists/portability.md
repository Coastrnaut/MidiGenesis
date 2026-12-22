# Portability Requirements Quality Checklist: MG-1639

**Purpose**: Unit tests for the requirements of the moved-archive asset check
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is "linked asset" defined in terms a reader can check? [Clarity, Spec §Input]
- [ ] CHK002 - Are the asset states and how each is decided stated? [Completeness, Spec §FR-003, Clarifications]
- [ ] CHK003 - Is "the old path" (source folder and asset sources) defined for the no-path check? [Clarity, Clarifications, Spec §FR-002]
- [ ] CHK004 - Is it stated where an asset is looked up, and that nowhere else is read? [Coverage, Spec §FR-003, §FR-005]

## Consistency and Coverage

- [ ] CHK005 - Are the "no listing" and "damaged listing" cases kept distinct? [Consistency, Spec §FR-004, Edge Cases]
- [ ] CHK006 - Is a repair or re-copy behaviour explicitly ruled in or out? [Scope, Clarifications]
- [ ] CHK007 - Is offline behaviour stated as a requirement, not only an assumption? [Coverage, Spec §FR-005]
- [ ] CHK008 - Is what is already on main separated from the new scope? [Scope, Spec §Input, Plan §research R1]

## Acceptance and Replay

- [ ] CHK009 - Are SC-001..SC-004 countable without listening or a second machine? [Measurability, Spec §Success Criteria]
- [ ] CHK010 - Is it stated that old archives and songs import and open unchanged, with no format change? [Coverage, Spec §FR-006, Assumptions]

## Notes

- Items are judged one by one; each ticked item names the section that meets it.
