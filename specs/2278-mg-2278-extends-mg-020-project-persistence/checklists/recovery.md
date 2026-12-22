# Recovery Requirements Checklist: MG-2278 Extends MG-020 Project persistence

**Purpose**: Unit tests for the requirements writing of MG-2278
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion met, not that it is built.
`/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [ ] CHK001 - Are all decline inputs listed for both recovery screens? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 - Is the only path that may remove the journal named? [Completeness, Spec §FR-004]
- [ ] CHK003 - Is "offered again" defined for both screens? [Clarity, Spec §FR-003]

## Requirement Clarity

- [ ] CHK004 - Is "unchanged" defined by bytes for the journal and for the workspace? [Clarity, Spec §Clarifications]
- [ ] CHK005 - Is the planted case defined so that a reverted product fails the test? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK006 - Do the Edge Cases (code decider out of scope) and FR-004 (only confirmed Discard removes) agree? [Conflict]
- [ ] CHK007 - Are the screen names consistent with the existing dialog titles? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK008 - Are SC-001..SC-003 countable (path counts named)? [Measurability]
- [ ] CHK009 - Is the acceptance test name stated? [Traceability, Spec §Input]

## Scenario and Edge Case Coverage

- [ ] CHK010 - Is Discard then a non-confirming answer covered? [Edge Case]
- [ ] CHK011 - Is the case where the kept journal could be overwritten by the new window covered? [Edge Case]
- [ ] CHK012 - Is the case where deleting the journal fails after a confirmed Discard stated? [Gap]

## Non-Functional and Scope

- [ ] CHK013 - Is offline / no provider / scratch folder stated for the test? [Spec §FR-005]
- [ ] CHK014 - Is the slot placement (studio window) and size stated? [Spec §Notes]

## Notes

- Reviewed in a separate step after generation.
