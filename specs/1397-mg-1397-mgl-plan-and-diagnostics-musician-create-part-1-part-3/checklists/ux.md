# UX Requirements Checklist: Apply a fix in the studio MGL editor (MG-1397)

**Purpose**: Unit tests for the requirements of MG-1397
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met.

## Requirement Completeness

- [x] CHK001 Are the conditions under which Apply fix is enabled fully specified (selection, fix present, text fix only, text unchanged)? [Completeness, Spec §FR-001, data-model.md]
- [x] CHK002 Is what happens after Apply (immediate re-check, no compile or commit) specified? [Completeness, Spec §FR-003, Clarifications]
- [x] CHK003 Are refusal outcomes and their messages specified? [Completeness, Spec §FR-004, contracts/apply-fix.md]

## Requirement Clarity

- [x] CHK004 Is "changes only the fix's edit ranges" defined measurably (bytes outside the ranges identical; result equals the core's application)? [Clarity, Spec §US1-2, SC-001]
- [x] CHK005 Is "stale" defined? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK006 Is Apply fix kept distinct from diagnostic row activation (caret move, MG-162)? [Consistency, Spec §Clarifications]
- [x] CHK007 Is the undo requirement consistent between the user story, FR-005 and SC-002 (exactly one undo step)? [Consistency]

## Scenario and Edge Case Coverage

- [x] CHK008 Are multi-edit fixes, non-ASCII text before the range and JSON-pointer-only fixes addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK009 Is Redo after Undo addressed? [Coverage, Spec §US1-4]

## Non-Functional

- [x] CHK010 Are keyboard reachability and accessible name/description required? [Accessibility, Spec §FR-006]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
