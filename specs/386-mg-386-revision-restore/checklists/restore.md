# Restore Requirements Checklist: MG-386 Revision restore

**Purpose**: Unit tests for the requirements of revision restore (reviewer-owned; requirement quality, not implementation)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means a reviewer judged the requirement-quality criterion satisfied. Generated items stay unchecked.
Defaults (autonomous run): depth standard, audience reviewer (lead), focus history invariants and hash equality.

## Requirement Completeness

- [x] CHK001 Is "exact restored content" defined as equality of the content hash of the whole version? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 Are all target forms (revision id, branch head, named version) specified? [Completeness, Spec §FR-003]
- [x] CHK003 Is what the restore records (target, decision, actor) specified? [Completeness, Spec §FR-004]
- [x] CHK004 Are all refusal cases with "nothing written" listed? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK005 Is "history still accessible" defined in verifiable terms (every version loadable with its hash; graph check clean)? [Clarity, Clarifications]
- [x] CHK006 Is the lock behaviour of restore stated unambiguously? [Clarity, Clarifications, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK007 Is the restore lock rule consistent with the existing undo/redo rule? [Consistency, Spec §Assumptions]
- [x] CHK008 Do restore and undo requirements agree (undo after restore returns the pre-restore content)? [Consistency, Spec §US1]

## Acceptance Criteria Quality

- [x] CHK009 Are SC-001..SC-004 measurable (100% hash equality, 0 graph findings, 0 writes on refusal, 3 actions)? [Measurability]

## Scenario and Edge Case Coverage

- [x] CHK010 Are equal content, stale head, unknown target and read-only covered? [Coverage, Spec §Edge Cases]
- [x] CHK011 Is restoring from another branch without moving that branch covered? [Coverage, Spec §US2]

## Non-Functional Requirements

- [x] CHK012 Is the absence of provider or network involvement stated? [Security, Spec §FR-008]
- [x] CHK013 Is keyboard access with an accessible list and at most 3 primary actions required? [Accessibility, Spec §FR-007]
- [x] CHK014 Does the preview avoid paths, prompts and credentials (counts and ids only)? [Privacy, Gap]
- [x] CHK015 Is durability stated (version, decision and head move in one transaction)? [Durability, Plan]

## Dependencies and Assumptions

- [x] CHK016 Are dependencies on MG-378, MG-379, MG-380, MG-382 and MG-383 recorded? [Dependency, Spec §Design basis]
- [x] CHK017 Is "partial restore = selective merge" documented as an assumption? [Assumption]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; history-neutral branch switch with origin guard, ID-matched diff, conflict-keeping three-way merge, keep-current default choices and restore-as-new cross-checked against oracles.
