# Requirements Checklist: Guides: Python in troubleshooting and SoundFont limits (MG-3530)

**Purpose**: Unit tests for the requirements of the guide edits and the new documentation check
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text adequate, not that the work is done. Reviewed by the
feature agent on 2026-12-18 under the lead's standing rule (checklists reviewed before analyze).

## Requirement Completeness

- [x] CHK001 Are both copies of the troubleshooting Python item named as targets? [Completeness, Spec §FR-001]
- [x] CHK002 Is "a user who does not need Python" defined (a studio user, not a person who builds from source)? [Clarity, Spec §Assumptions]
- [x] CHK003 Are both guide limits (size, minimum version) and their product counterparts named? [Completeness, Spec §FR-003, Key Entities]
- [x] CHK004 Is the set of planted cases enumerated, with a count? [Completeness, Spec §FR-004, §SC-002, Plan §Summary]

## Requirement Clarity

- [x] CHK005 Is the unit conversion between the guide (GiB) and the product (bytes) stated? [Clarity, Spec §Edge Cases]
- [x] CHK006 Is the behaviour for a product size that is not a whole number of GiB defined (fail, not round)? [Edge Case, Spec §Edge Cases]
- [x] CHK007 Is a missing statement treated as a failure rather than a pass? [Clarity, Spec §US2 scenario 5]

## Requirement Consistency

- [x] CHK008 Do the spec's 5 planted cases match the plan's list (guide size, guide version, no size statement, product size, product version)? [Consistency, Spec §SC-002, Plan §Summary]
- [x] CHK009 Is the gate placement consistent between the clarification and FR-005? [Consistency, Spec §Clarifications, §FR-005]

## Scope, Dependencies and Assumptions

- [x] CHK010 Is the minimum file size (12 bytes) explicitly out of scope with a reason? [Scope, Spec §Edge Cases]
- [x] CHK011 Is the no-product-code boundary stated? [Scope, Spec §FR-006]
- [x] CHK012 Are the registration obligations (gate list, no pass pattern so no honesty entry, LOC class row) addressed? [Dependency, Plan §Constitution Check]
- [x] CHK013 Is the test-audit table row handled (generated table, completeness test not registered)? [Assumption, Research §R3]

## Notes

- 13/13 items reviewed and met; no spec change needed.
