# Startup Requirements Checklist: MG-2483

**Purpose**: Requirements quality for the damaged-preference startup case
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean implementation is done.

## Clarity

- [x] CHK001 - Is "pending project" defined in checkable terms? [Clarity, Spec §Input]
- [x] CHK002 - Are the damaged-value kinds listed concretely, and is empty distinguished from damaged? [Clarity, Spec §Clarifications, §FR-001]
- [x] CHK003 - Is the fallback for each value (Compose, Simple) stated? [Clarity, Spec §FR-001]

## Coverage

- [x] CHK004 - Are the three combinations (workspace only, level only, both) required? [Coverage, Spec §SC-001]
- [x] CHK005 - Is behaviour before the song opens specified for both workspace commands and song commands? [Coverage, Spec §FR-002]
- [x] CHK006 - Is the state after the song opens specified field by field? [Measurability, Spec §FR-003]
- [x] CHK007 - Is a failed song open after the restore addressed? [Edge Case, Spec §Edge Cases]

## Consistency and Boundaries

- [x] CHK008 - Is the studio window part clearly separated as a split, with its own expected notice text and save behaviour? [Consistency, Spec §FR-005, §Assumptions]
- [x] CHK009 - Is it stated that the saved setting never enters the song? [Spec §FR-004]
- [x] CHK010 - Is the unchanged gated MG-393 test named as a rerun? [Spec §SC-003]
