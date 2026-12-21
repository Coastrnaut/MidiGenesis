# UX and Requirements Quality Checklist: MG-2243

**Purpose**: Validate that the requirements for findings support, whole-song findings and the channel overflow fix are complete, clear and testable
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 - Are all four forms of the support statement (both parts, confidence only, notes only, neither) specified? [Completeness, Spec §FR-001, Edge Cases]
- [ ] CHK002 - Is the position of the support statement in the text line and in the table specified? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the status wording for a whole-song activation specified? [Completeness, Spec §FR-005]
- [ ] CHK004 - Is the exact edit of the channel overflow fix (statement, position, condition) specified? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK005 - Is "whole song" defined by measurable conditions rather than by finding kind? [Clarity, Spec §FR-003]
- [ ] CHK006 - Is the number format of the confidence stated? [Clarity, Clarifications]
- [ ] CHK007 - Is "support" defined as recorded evidence and not as a quality reading? [Clarity, Assumptions]

## Requirement Consistency

- [ ] CHK008 - Is the Support column position consistent between the clarification, FR-002 and the contract? [Consistency]
- [ ] CHK009 - Do the proved asks (AC-2, AC-4) name tests that exist and leave those outputs unchanged? [Consistency, Spec §FR-010]

## Scenario and Edge Case Coverage

- [ ] CHK010 - Are findings of bars 1-N that cite notes excluded from whole-song, with the reason stated? [Edge Case, Spec Edge Cases]
- [ ] CHK011 - Is the empty-song case addressed for whole-song findings? [Edge Case]
- [ ] CHK012 - Is the case of a plan that already has CHANNELS REPEAT, and of MGL JSON input, addressed for the fix? [Edge Case, Spec §FR-006]

## Accessibility and Non-Functional

- [ ] CHK013 - Are keyboard route and accessible name of the new column specified, with no new shortcut to clash? [Accessibility, Spec §FR-009]
- [ ] CHK014 - Are offline and no-storage rules stated for viewing and fixing? [Privacy, Spec §FR-008]

## Acceptance Criteria Quality

- [ ] CHK015 - Do the success criteria name planted faults the tests must reject? [Measurability, Spec §SC-002]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
