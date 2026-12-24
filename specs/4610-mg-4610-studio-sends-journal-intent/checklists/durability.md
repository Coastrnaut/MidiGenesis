# Durability Requirements Checklist: Studio sends journal their intent

**Purpose**: Unit tests for the requirements of MG-4610
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means an outside reader judged the requirement text good enough. The writer left every box open.

## Requirement Completeness

- [ ] CHK001 - Are the contents of a request intent (task, digest, linked attempt) stated? [Completeness, Spec §Words]
- [ ] CHK002 - Is the order (save, dispatch mark, send) stated with "one save" for intent and reservation? [Completeness, Spec §FR-001, §FR-003]
- [ ] CHK003 - Are all closing outcomes (receipt, failure, left dispatched) covered? [Coverage, Spec §FR-004, §FR-005]

## Requirement Clarity

- [ ] CHK004 - Are "task send" and "verb send" defined so a reader can sort every studio path? [Clarity, Spec §Words, §Clarifications]
- [ ] CHK005 - Is "uncertain" defined with what the person sees and what is charged? [Clarity, Spec §Words]

## Requirement Consistency

- [ ] CHK006 - Do the requirements agree with MG-341 (no automatic resend) and MG-833 (studio recovery)? [Consistency, Spec §Facts]
- [ ] CHK007 - Is the failure record consistent with "no answer text" (MG-340)? [Consistency, Spec §FR-004]
- [ ] CHK008 - Does the verb-send guide sentence agree with what the code keeps? [Consistency, Spec §FR-006]

## Scenario Coverage

- [ ] CHK009 - Is the failed intent save covered with its pause code and reservation release? [Exception Flow, Spec §FR-002]
- [ ] CHK010 - Are adopted reservations (MG-494), read-only songs and repeated sends of one task covered? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK011 - Can SC-001 and SC-002 be measured with the stand-in provider alone? [Measurability]
- [ ] CHK012 - Is the planted fault tied to one named test? [Measurability, Spec §SC-003]

## Scope

- [ ] CHK013 - Is the owner's other choice (fix the guide only) named? [Scope, Spec §Clarifications]
- [ ] CHK014 - Is the split rule for an oversized change stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these boxes; it does not change them.
