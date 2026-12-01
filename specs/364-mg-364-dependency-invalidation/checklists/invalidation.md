# Invalidation Requirements Quality Checklist: MG-364 Dependency invalidation

**Purpose**: Reviewer-owned unit tests for the dependency invalidation requirements.
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement quality satisfied; items are left unchecked for the lead.

## Requirement Completeness

- [ ] CHK001 - Are all dependency kinds (harmony, motif, lock, notes, constraint, plan) defined for both read sets and changes? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 - Is the default read set specified for each of the eight task kinds? [Completeness, Clarifications]
- [ ] CHK003 - Are candidates' dependencies defined (task reads plus own footprint)? [Completeness, Gap]
- [ ] CHK004 - Is the content of a durable stale label enumerated? [Completeness, Spec §US3]

## Requirement Clarity

- [ ] CHK005 - Is "intersects" defined per dependency kind (bars, ids, tracks)? [Clarity, Spec §FR-003]
- [ ] CHK006 - Is it clear that both old and new positions of a moved item count? [Clarity, Clarifications]
- [ ] CHK007 - Is the treatment of final tasks unambiguous? [Clarity, Spec §FR-007]

## Requirement Consistency

- [ ] CHK008 - Is the label approach consistent with the MG-357 lifecycle (no new state)? [Consistency, Clarifications]
- [ ] CHK009 - Is the footprint definition shared with MG-362/MG-365? [Consistency, plan]

## Acceptance Criteria and Coverage

- [ ] CHK010 - Is the fixture matrix size and composition measurable? [Measurability, Spec §SC-001]
- [ ] CHK011 - Are no-op revisions, empty read sets and whole-song reads covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 - Is idempotency of labelling specified with its key? [Clarity, Spec §FR-005]
- [ ] CHK013 - Is it explicit that invalidation never dispatches work or changes branches? [Safety, Spec §FR-008]
- [ ] CHK014 - Is the approval-offer filter for stale candidates specified? [Coverage, Spec §FR-006]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
