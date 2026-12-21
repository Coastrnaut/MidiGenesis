# Fill Requirements Checklist: Insert a drum fill before the selected section

**Purpose**: Unit tests for the preview, keep, undo, lock and accessibility requirements of MG-3834
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.
Reviewed 2026-12-21; CHK003 and CHK008 led to spec changes (variation range, partial locks).

## Requirement Completeness

- [x] CHK001 - Is it stated that a preview changes nothing, including history, versions and unsaved state? [Completeness, Spec §FR-003]
- [x] CHK002 - Are the contents of the preview (bar, section, part, counts) listed? [Completeness, Spec §FR-004]
- [x] CHK003 - Is the range and first value of the variation number stated? [Clarity, Spec §FR-001]

## Requirement Clarity

- [x] CHK004 - Is the fill's extent defined as one exact bar and one part? [Clarity, Spec §FR-002, FR-006]
- [x] CHK005 - Is "one revision" defined for both a plain song and a song workspace? [Clarity, Spec §FR-005, SC-002]
- [x] CHK006 - Is "the selected section" defined, and how the timeline sets it? [Clarity, Spec §FR-011, Clarifications]

## Requirement Consistency

- [x] CHK007 - Do the refusal codes agree between FR-010, the edge cases and the contract? [Consistency, Spec §FR-010]
- [x] CHK008 - Are whole-bar locks, partial locks and single locked notes each decided? [Consistency, Spec Edge Cases]

## Acceptance Criteria Quality

- [x] CHK009 - Can SC-001 to SC-005 be decided by comparing saved forms and counts? [Measurability, Spec §SC]
- [x] CHK010 - Does a criterion exist for the planted failure of the ledger? [Traceability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are the first section, no drum part, no sections and an unchanged result covered? [Coverage, Spec Edge Cases]
- [x] CHK012 - Is the loss of a preview after any change of input or song defined? [Coverage, Spec §FR-009]
- [x] CHK013 - Is a failed save or read-only workspace at Keep addressed? [Coverage, Spec Edge Cases]

## Non-Functional Requirements

- [x] CHK014 - Are keyboard access and accessible names required for every new control? [Accessibility, Spec §FR-012]
- [x] CHK015 - Is it stated that nothing is sent? [Privacy, Spec §FR-013]

## Dependencies & Assumptions

- [x] CHK016 - Is the difference from the notes of the MCP tool stated openly? [Assumption, Spec §Assumptions]
