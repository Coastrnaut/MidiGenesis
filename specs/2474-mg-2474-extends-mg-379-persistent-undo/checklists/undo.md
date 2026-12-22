# Undo Requirements Checklist: MG-2474 Extends MG-379 Persistent undo

**Purpose**: Unit tests for the requirements writing of MG-2474
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion met, not that it is built.
`/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [ ] CHK001 - Is a "gesture" defined so that its boundary can be decided without the GUI? [Clarity, Spec §Key Entities]
- [ ] CHK002 - Are both ways the autosave stores gestures (immediate flush and background store) covered? [Gap, Spec §FR-001]
- [ ] CHK003 - Are the fields of the playable identity listed? [Completeness, Spec §FR-003]
- [ ] CHK004 - Are the three actors and how each changes the song stated? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 - Is "restart" defined (what is destroyed, what is reopened)? [Clarity, Clarifications]
- [ ] CHK006 - Is "equal to the state before the gesture" defined by named parts (notes, locks, plan state)? [Clarity, Spec §FR-002]
- [ ] CHK007 - Is "separate code" for the playable comparison defined? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK008 - Do the flush sizes in SC-001 and the scenarios agree? [Consistency]
- [ ] CHK009 - Is the "test addition, fix only in path" rule consistent with FR-007 (no stored change)? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK010 - Does each AC name its test and the planted case it rejects? [Measurability, Spec §FR-006]
- [ ] CHK011 - Can SC-002 (byte-identical export) be decided objectively? [Measurability]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Is the interrupted flush (stop before the transaction commits) specified? [Edge Case]
- [ ] CHK013 - Is a new gesture after undo (redo cleared) specified? [Edge Case]
- [ ] CHK014 - Is the assistant's draft branch staying unchanged by undo on main specified? [Coverage]
- [ ] CHK015 - Is a flush refused by a stale token (another window committed first) specified? [Gap, Exception Flow]

## Constraints

- [ ] CHK016 - Are replay of stored workspaces and no-provider tests stated? [Spec §FR-007]
- [ ] CHK017 - Is the GUI input mapping marked as a split with its slot? [Spec §FR-008]

## Notes

- Reviewed in a separate step after generation.
