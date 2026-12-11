# Review Checklist: RC1 internal closeout record (RP-192)

**Purpose**: Unit tests for the requirements of RP-192 (inventory completeness, no invented values, closeout items)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Is every unit kind that needs a row (entries, side lines, paid lines, blocks, lanes) named with its count? [Completeness, Spec §Clarifications, §SC-001]
- [x] CHK002 Are all seven inventory columns defined? [Completeness, Spec §FR-001, data-model.md]
- [x] CHK003 Are receipts 1-4, M-28, M-29, the placeholders and REV-17 each required with a close condition? [Completeness, Spec §FR-004..FR-006]
- [x] CHK004 Is the disclosure checklist's size stated (42 entries plus 32 Table 11 items)? [Completeness, Spec §SC-004]
- [x] CHK005 Are the RP-A folds (R19-01, 02, 09, 17, 36) traced to a part of the record? [Gap, Spec §Context]

## Requirement Clarity

- [x] CHK006 Is "invented value" made testable (every non-unknown cell cites a source)? [Clarity, Spec §SC-002]
- [x] CHK007 Is the set of values allowed before T6 stated precisely? [Clarity, Spec §FR-002, research.md R2]
- [x] CHK008 Is "non-writer reviewer" defined? [Clarity, Spec §Clarifications]
- [x] CHK009 Is the difference between the b97 placeholder count and the current marker count addressed? [Clarity, Spec §Edge Cases, research.md R3]

## Requirement Consistency

- [x] CHK010 Does the E44-r2 requirement (class D final, own row, no rerun) match the manuscript's Slot D wording? [Consistency, Spec §FR-003]
- [x] CHK011 Do the success criteria match the ledger acceptance item by item? [Consistency, Spec §SC-001..SC-005]
- [x] CHK012 Is the status vocabulary the same in data-model.md and the REV-11 fill sheets? [Consistency, data-model.md]

## Scenario and Edge Case Coverage

- [x] CHK013 Are units with no run of record and lanes not started at writing covered without guessing? [Edge Case, Spec §Edge Cases]
- [x] CHK014 Is a reworded disclosure sentence handled? [Edge Case, Spec §Edge Cases]
- [x] CHK015 Is a Given/When/Then scenario given for each user story? [Acceptance Criteria, Spec §User Scenarios]

## Dependencies and Constraints

- [x] CHK016 Are the T6 and RP-031 dependencies stated and the blocked tasks identified? [Dependency, Spec §FR-008]
- [x] CHK017 Are the outcome-blind, holdout and no-frozen-edit rules requirements? [Constraint, Spec §FR-009]
- [x] CHK018 Is the record's separation from any study, registration or publication stated? [Constraint, Spec §FR-010]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
