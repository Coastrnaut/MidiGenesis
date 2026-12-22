# Branch Backup and Restore-Keeps-Live-Edit Checklist: MG-2458

**Purpose**: Requirements-quality review of scheduled backups holding an unpromoted branch, the rotation guard, and both restore paths
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item satisfied, not that code is complete.

## Requirement Completeness

- [ ] CHK001 Is "every version on it" defined so the set of an unpromoted branch's versions is unambiguous at each tick? [Completeness, Spec §FR-001]
- [ ] CHK002 Are both restore paths (as a new workspace and inside the live song) covered by separate requirements? [Completeness, Spec §FR-004, §FR-005]
- [ ] CHK003 Is the not-due tick's expected outcome (no backup written) stated? [Completeness, Spec §Edge Cases, Clarifications]

## Requirement Clarity

- [ ] CHK004 Is "only holder of a version" defined in terms of the live song and the backups that stay? [Clarity, Spec §FR-003, §Assumptions]
- [ ] CHK005 Are the tick times and the interval stated as exact values? [Clarity, Clarifications]
- [ ] CHK006 Is "the snapshot's content" defined by a comparable identity (content hash), not by appearance? [Clarity, Spec §FR-005, Plan §Design]

## Requirement Consistency

- [ ] CHK007 Do the keep counts in the spec scenarios, clarifications, plan and research agree (default during ticks, 2 for the plan)? [Consistency, Spec §US1, Research R2]
- [ ] CHK008 Does the guarded rotation input agree across spec assumptions, plan and research R1 (left out of live and newer listings)? [Consistency]
- [ ] CHK009 Do the contract's pass lines and test names match the spec's Independent Test names? [Consistency, Contract]

## Acceptance Criteria Quality

- [ ] CHK010 Are SC-001..SC-003 counted outcomes (3 of 3, 1 of 1, 0 changes, 1 version) that can be checked objectively? [Measurability, Spec §SC]
- [ ] CHK011 Does each acceptance criterion have a planted fault it must catch? [Acceptance Criteria, Contract]

## Scenario and Edge Coverage

- [ ] CHK012 Is the "other branches' heads unchanged" requirement stated for the in-song restore? [Coverage, Spec §US2/AC2]
- [ ] CHK013 Is the undo after an in-song restore specified as one step with a named expected content? [Coverage, Spec §US2/AC3]
- [ ] CHK014 Are out-of-scope items (power loss, discarding branches) named? [Coverage, Spec §Edge Cases, §Assumptions]

## Non-Functional, Dependencies and No-Write Rules

- [ ] CHK015 Is it stated that no product code, schema, golden or existing workspace changes, and how a found gap is handled? [Non-Functional, Spec §FR-006, Plan §Summary]
- [ ] CHK016 Is it stated that the checks write only under a temporary folder and use no provider? [No-write, Contract, Spec §Assumptions]
- [ ] CHK017 Are the reused passed features (MG-347, MG-348, MG-349, MG-386, MG-379) named as dependencies? [Dependency, Plan §Summary, Research]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
