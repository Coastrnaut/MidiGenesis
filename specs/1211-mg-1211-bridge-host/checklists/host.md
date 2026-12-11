# Requirements Quality Checklist: tool bridge host (MG-1211)

**Purpose**: Unit tests for the requirements of parity with the API loop, limits, stop rules and journal hooks
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Parity

- [x] CHK001 - Is "identical" defined by the compared fields (result text, error flag, event fields)? [Clarity, Spec §FR-004, SC-001]
- [x] CHK002 - Is the reference behaviour named precisely (the API tool loop's per-call rules), with the message texts it must match? [Clarity, Spec §FR-002, contracts/host.md]
- [x] CHK003 - Is the lock behaviour attributed to the handlers rather than new host logic? [Consistency, Spec Assumptions]

## Limits

- [x] CHK004 - Is the whole-loop cap given as a formula with its clamp and failure code? [Clarity, Spec §FR-005, research R2]
- [x] CHK005 - Is it stated whether saved results count toward the cap? [Completeness, Clarifications]
- [x] CHK006 - Are both result rules (clipping and byte bound) specified with their selection condition? [Completeness, Spec §FR-003]

## Stop rules

- [x] CHK007 - Are all stop causes listed with their failure codes? [Completeness, Spec §FR-002, FR-005, FR-006, FR-008]
- [x] CHK008 - Is the behaviour after a stop defined for every message kind? [Coverage, Spec §FR-007, contracts/host.md]
- [x] CHK009 - Is the answer to the call that passes the invalid-input limit defined? [Edge Case, Clarifications]

## Journal

- [x] CHK010 - Is the hook order (saved result, before, after) and the failure handling specified? [Completeness, Spec §FR-008]
- [x] CHK011 - Is the iteration number given to hooks and events defined for CLI calls? [Clarity, Spec Assumptions]

## Isolation and scope

- [x] CHK012 - Are the connection rules (one bridge, unique name, no network) stated? [Completeness, Spec §FR-009]
- [x] CHK013 - Are malformed-message answers distinguished from invalid tool inputs? [Clarity, Spec Edge Cases]
- [x] CHK014 - Are the owner's CLI-default rulings that apply cited with time and wording? [Traceability, Spec Assumptions]
- [x] CHK015 - Is each success criterion measurable? [Measurability, Spec §SC-001..004]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
