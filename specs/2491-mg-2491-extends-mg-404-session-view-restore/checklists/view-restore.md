# View Restore Requirements Checklist: MG-2491

**Purpose**: Requirements quality for selection storage, opening decision, read-only restore, clamp and guard
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Is the compatibility rule for views saved before this feature stated (missing field, byte-identical empty selection)? [Completeness, Spec §FR-002]
- [x] CHK002 - Are the limits on the stored selection (count, bytes) and their errors stated? [Completeness, Spec §Clarifications]
- [x] CHK003 - Is the state that restoring must leave unchanged listed item by item? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK004 - Is "readable saved view" defined (which failures make it unreadable)? [Clarity, Spec §FR-003]
- [x] CHK005 - Are the clamp bounds given as formulas with their inputs? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK006 - Does AC-2's "while the loaded revision is unchanged" agree with the edge case that a changed version still uses the saved viewport? [Consistency, Spec §Edge Cases]
- [x] CHK007 - Are the SC test names one per AC and matching the ledger's backlog.r8_218 prefix? [Consistency, Spec §SC]

## Acceptance Criteria Quality

- [x] CHK008 - Does each planted copy in FR-007 map to one SC and one oracle? [Measurability, Spec §FR-007]

## Edge Cases & Dependencies

- [x] CHK009 - Is the songs-without-tracks case for the hide guard stated? [Edge Case, Spec §Edge Cases]
- [x] CHK010 - Is the split boundary (core versus studio window) and the owner-start label recorded? [Spec §FR-008, Assumption]
