# Undo Requirements Checklist: MG-2474 Extends MG-379 Persistent undo

**Purpose**: Unit tests for the requirements writing of MG-2474
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion met, not that it is built.
`/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [x] CHK001 - Is a "gesture" defined so that its boundary can be decided without the GUI? [Clarity, Spec §Key Entities]
- [x] CHK002 - Are both ways the autosave stores gestures (immediate flush and background store) covered? [Gap, Spec §FR-001]
- [x] CHK003 - Are the fields of the playable identity listed? [Completeness, Spec §FR-003]
- [x] CHK004 - Are the three actors and how each changes the song stated? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK005 - Is "restart" defined (what is destroyed, what is reopened)? [Clarity, Clarifications]
- [x] CHK006 - Is "equal to the state before the gesture" defined by named parts (notes, locks, plan state)? [Clarity, Spec §FR-002]
- [x] CHK007 - Is "separate code" for the playable comparison defined? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK008 - Do the flush sizes in SC-001 and the scenarios agree? [Consistency]
- [x] CHK009 - Is the "test addition, fix only in path" rule consistent with FR-007 (no stored change)? [Consistency]

## Acceptance Criteria Quality

- [x] CHK010 - Does each AC name its test and the planted case it rejects? [Measurability, Spec §FR-006]
- [x] CHK011 - Can SC-002 (byte-identical export) be decided objectively? [Measurability]

## Scenario and Edge Case Coverage

- [x] CHK012 - Is the interrupted flush (stop before the transaction commits) specified? [Edge Case]
- [x] CHK013 - Is a new gesture after undo (redo cleared) specified? [Edge Case]
- [x] CHK014 - Is the assistant's draft branch staying unchanged by undo on main specified? [Coverage]
- [x] CHK015 - Is a flush refused by a stale token (another window committed first) specified? [Gap, Exception Flow]

## Constraints

- [x] CHK016 - Are replay of stored workspaces and no-provider tests stated? [Spec §FR-007]
- [x] CHK017 - Is the GUI input mapping marked as a split with its slot? [Spec §FR-008]

## Notes

- Review 2026-12-22: 17/17 ticked after fixes. CHK002: FR-001 names both store paths (flush and background).
  CHK015: edge case for a flush refused by a stale version added.
