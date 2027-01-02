# Recovery Requirements Checklist: MG-2278 Extends MG-020 Project persistence

**Purpose**: Unit tests for the requirements writing of MG-2278
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion met, not that it is built.
`/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [x] CHK001 - Are all decline inputs listed for both recovery screens? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK002 - Is the only path that may remove the journal named? [Completeness, Spec §FR-004] (the classic journal; the song workspace question has no Discard)
- [x] CHK003 - Is "offered again" defined for both screens? [Clarity, Spec §FR-003]

## Requirement Clarity

- [x] CHK004 - Is "unchanged" defined by bytes for the journal and for the workspace? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is the planted case defined so that a reverted product fails the test? [Clarity, Spec §Independent Test]

## Requirement Consistency

- [x] CHK006 - Do the Edge Cases (code decider out of scope) and FR-004 (only confirmed Discard removes) agree? [Conflict]
- [x] CHK007 - Are the screen names consistent with the existing dialog titles? [Consistency]

## Acceptance Criteria Quality

- [x] CHK008 - Are SC-001..SC-003 countable (path counts named)? [Measurability]
- [x] CHK009 - Is the acceptance test name stated? [Traceability, Spec §Input]

## Scenario and Edge Case Coverage

- [x] CHK010 - Is Discard then a non-confirming answer covered? [Edge Case]
- [x] CHK011 - Is the case where the kept journal could be overwritten by the new window covered? [Edge Case]
- [x] CHK012 - Is the case where deleting the journal fails after a confirmed Discard stated? [Gap]

## Non-Functional and Scope

- [x] CHK013 - Is offline / no provider / scratch folder stated for the test? [Spec §FR-005]
- [x] CHK014 - Is the slot placement (studio window) and size stated? [Spec §Notes]

## Notes

- Review 2026-12-22: 14/14 ticked after fixes. CHK006: FR-004 contradicted the code-decider edge case; FR-004 now
  scoped to the screen. CHK007: dialog titles named in Key Entities. CHK012: failed-delete edge case added.
