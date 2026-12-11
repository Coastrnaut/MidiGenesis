# Review Checklist: Coverage index research rows (RP-209)

**Purpose**: Unit tests for the requirements text (count reconciliation, lead ownership, row shape, residual dispositions)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text meets the item. Evaluated by the research agent at the research
lead's request (autonomous run); fixes made to the spec are noted.

## Requirement Completeness

- [x] CHK001 Are the two refreshed rows and the reason for each named? [Completeness, Spec §FR-002]
- [x] CHK002 Are rows required for every research ledger id not yet in the index? [Completeness, Spec §FR-002, §SC-001]
- [x] CHK003 Are the 50 red-team lines enumerated by origin with a source-id scheme? [Completeness, Spec §FR-003, §Clarifications]
- [x] CHK004 Is the delivery time of the residual dispositions stated relative to the allocation window? [Gap, Spec §FR-010] (fixed)

## Requirement Clarity

- [x] CHK005 Is "counts match steer §7" defined as a family split (research 142 of 281, lead 139, RT 50, RP outside)? [Clarity, Spec §Clarifications, §US2]
- [x] CHK006 Is the row shape (11 fields, unique id, 12-word requirement, code set) stated? [Clarity, Spec §FR-004]
- [x] CHK007 Is the RP row rule named so the rows are reproducible? [Clarity, Spec §FR-008]

## Requirement Consistency

- [x] CHK008 Is lead ownership of the index and check consistent across FR-007, SC-005 and the Context? [Consistency]
- [x] CHK009 Are the merged counts (40/102/232/50) consistent between US1 AS2 and SC-001/SC-002? [Consistency] (fixed: SC-001 names the ledger commit)

## Acceptance Criteria Quality

- [x] CHK010 Are SC-001..SC-006 countable, with the lead-run check marked as blocked on the lead? [Measurability, Spec §SC-006]

## Scenario and Edge Case Coverage

- [x] CHK011 Are ledger growth, shared-evidence red-team lines, PARKED homes and a kept three-family check addressed? [Edge Case, Spec §Edge Cases]

## Outcome-blindness and Safety

- [x] CHK012 Are forbidden edits (index, check, tools, tests, b104 files) and no-build limits stated? [Coverage, Spec §FR-007, §FR-009]

## Notes

- 12/12 ticked after two spec fixes (FR-010, SC-001).
