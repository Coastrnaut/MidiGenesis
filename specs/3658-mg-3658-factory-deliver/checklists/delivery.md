# Delivery Requirements Checklist: MG-3658

**Purpose**: Unit tests for the delivery requirements
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

- [x] CHK001 - Is the precondition (clean check, ready state, latest attempt) stated with refusal codes? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 - Is the naming rule exact (pattern, clean rule, cut lengths, track count)? [Clarity, Spec §FR-002, Edge Cases]
- [x] CHK003 - Is write-once stated for every file, including the delivery record and versions? [Consistency, Spec §FR-003]
- [x] CHK004 - Is a foreign folder defined and refused? [Clarity, Spec §FR-004]
- [x] CHK005 - Is every field of the delivery record listed, credit none included? [Completeness, Spec §FR-005]
- [x] CHK006 - Is the deliver event's content and its effect on the checker stated? [Consistency, Spec §FR-006, Clarifications]
- [x] CHK007 - Are index column mapping, line endings, BOM, duplicate path and note text specified? [Completeness, Spec §FR-007, US3]
- [x] CHK008 - Is the print store rule (delivered only, duplicate refused) specified? [Completeness, Spec §FR-008]
- [x] CHK009 - Is the holdout guard on every path stated? [Coverage, Spec §FR-009]
- [x] CHK010 - Is preview scoped out of this drop without a DAW in build, tests or gates? [Scope, Spec §FR-009]
- [x] CHK011 - Are exit codes defined? [Completeness, Spec §FR-010]
- [x] CHK012 - Are refusal cases measurable as zero files written? [Measurability, Spec §SC-004]

## Notes

- Reviewed 2026-12-17; all met. Preview (AC-2) is satisfied by being off by default with no renderer called in this drop.
