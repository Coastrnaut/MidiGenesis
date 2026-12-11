# Inventory Review Checklist: docs/lab inventory and merge plan (RP-189)

**Purpose**: Unit tests for the requirements of RP-189: inventory completeness, protected-file safety, honest counts,
plain English.
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item; it does not mean the work is done.
Depth: standard; audience: research lead (author) before implement.

## Requirement Completeness

- [x] CHK001 Are all inventory columns named, ordered and defined? [Completeness, Spec §FR-001, contracts/inventory-tsv.md]
- [x] CHK002 Is the exact listing command and the need to name its commit specified? [Completeness, Spec §FR-002]
- [x] CHK003 Is every class value (registered, frozen, parked, living, dated-record, data, generated) defined in Terms? [Completeness, Spec §Terms]
- [x] CHK004 Are the 19 research targets enumerated (T1-T11, R1-R8) with a source? [Completeness, Spec §Terms, research.md D4]
- [x] CHK005 Is a target rule given for every top-level folder in scope, not only `docs/lab/paper/`? [Completeness, Spec §FR-007, research.md D4]
- [x] CHK006 Are the reviews.md items 21 and 22 dispositions required with a stated outcome each? [Completeness, Spec §FR-010]

## Protected-File Safety

- [x] CHK007 Is "registration path" defined by the repath.cpp rule rather than a hand list? [Clarity, Spec §FR-003]
- [x] CHK008 Is the a9 Q10-Q14 exception (retire after X06 plus amendment, bytes at a named commit) stated so it cannot be read as permission to merge a record? [Consistency, Spec §FR-009]
- [x] CHK009 Is the parked record named by path and its action fixed as keep-protected? [Clarity, Spec §FR-005]
- [x] CHK010 Is the treatment of parked records outside the inventory scope (steer 11.10, DV list) stated? [Coverage, Spec §FR-005]
- [x] CHK011 Does the spec forbid any move, rename, delete or edit, with a measurable check? [Measurability, Spec §FR-011, SC-005]
- [x] CHK012 Is holdout exclusion stated for the listing and the reader scan? [Coverage, Spec §Terms, plan Constraints]

## Counts Honesty

- [x] CHK013 Are the counts to report (all files, `.md` pages, protected, research after cut, total) each named? [Completeness, Spec §FR-008]
- [x] CHK014 Is engineering's share of the 40 required to be quoted from a source rather than estimated? [Clarity, Spec §FR-008, Assumptions]
- [x] CHK015 Are reader counts labelled as lower bounds with the reason? [Clarity, Spec §Clarifications, research.md D3]
- [x] CHK016 Is the difference between the briefed 23 registration paths and the recomputed number required to be reported rather than forced? [Consistency, research.md D2]

## Consistency and Scope

- [x] CHK017 Is a9 the single authority for `docs/lab/paper/` targets, with differences listed? [Consistency, Spec §FR-006]
- [x] CHK018 Is the one-home rule for spec files stated and spec folders kept out of the 40 count? [Consistency, Spec §FR-012]
- [x] CHK019 Are the RP-233 hand-over fields (path list, class) fixed in a contract? [Traceability, Spec §User Story 4, contracts/inventory-tsv.md]
- [x] CHK020 Are edge cases (files newer than a9, shared base names, scripts, engineering-owned files, untracked files) addressed? [Edge Case, Spec §Edge Cases]

## Plain English

- [x] CHK021 Is the map required to be readable with English and basic programming only, with no pattern syntax? [Clarity, Spec §FR-013]
- [x] CHK022 Is the owner's basis quoted verbatim with time? [Traceability, Spec §Owner basis]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
