# Plan History Read Checklist: A long workspace keeps every plan readable (MG-4169)

**Purpose**: Unit tests for the requirements of the plan history read (failure path, unchanged small workspaces, user's way, store compatibility)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are all plan operations that depend on the history (list, load, save, reject, alternative, start) named as covered? [Completeness, Spec §FR-002]
- [ ] CHK002 - Is the behaviour when the history read fails defined for every one of those operations, not only the list? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is it stated that nothing is written when the history read fails? [Gap]
- [ ] CHK004 - Are decisions (reject, start) older than the old window covered, not only revisions? [Coverage, Spec §US1-3]

## Requirement Clarity

- [ ] CHK005 - Is the error code and the content of its message specified exactly enough to test? [Clarity, Spec §FR-003]
- [ ] CHK006 - Is "the workspace's own records" defined (which subject, which kinds are folded)? [Clarity, Spec §Key Entities]
- [ ] CHK007 - Is "same result as today" for small workspaces defined by the fields compared? [Measurability, Spec §FR-005]

## Requirement Consistency

- [ ] CHK008 - Do the clarification "no partial list" and FR-003/FR-006 agree on what the panel shows? [Consistency, Spec §Clarifications]
- [ ] CHK009 - Is FR-004 (unreadable record keeps orch.plan.record) consistent with the new history error, with no overlap? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [ ] CHK010 - Is the number of other records in the acceptance test stated (more than 100,000)? [Measurability, Spec §SC-001]
- [ ] CHK011 - Is a planted fault named that makes the AC-1 test fail on the old read? [Acceptance Criteria, Spec §SC-004]
- [ ] CHK012 - Is a user's-way test (the studio plan editor) required, not only a core check? [Coverage, Spec §US1]

## Dependencies & Assumptions

- [ ] CHK013 - Is the assumption that both stores offer an all-records read of one subject in write order documented and checked against the code? [Assumption, Plan §Technical Context]
- [ ] CHK014 - Are "no schema change, no migration, nothing deleted" stated as requirements or constraints? [Gap, Spec §Edge Cases]
- [ ] CHK015 - Is the test-only nature of the store hook for AC-2 stated, so it cannot change product behaviour? [Assumption, Plan §Design]

## Notes

- Judge each item against spec.md and plan.md; fix the documents where an item is not met.
