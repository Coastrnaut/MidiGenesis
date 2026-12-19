# Bench requirements checklist: MG-1295

**Purpose**: Unit tests for the requirements of the commit/Undo bench
**Created**: 2026-12-18

`[x]` means the reviewer judged the requirement text satisfactory; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are the three stages and the start/end point of each defined (preview, release-to-commit, Undo)? [Completeness, Spec §FR-001, Assumptions]
- [x] CHK002 - Is the note multiset defined with its fields and with ids excluded? [Completeness, Spec §FR-002, US1-2]
- [x] CHK003 - Is the edit made by the bench specified deterministically? [Completeness, Clarifications]
- [x] CHK004 - Is the version count after commit and after Undo stated? [Completeness, Spec US1-1]

## Requirement Clarity

- [x] CHK005 - Are the budgets quantified per stage with the fixture they apply to? [Clarity, Spec US1-3, SC-003]
- [x] CHK006 - Is "optimized builds only" stated for the timing verdict and the unoptimized behaviour defined? [Clarity, Spec §FR-004, US1-3]

## Requirement Consistency

- [x] CHK007 - Do the plant budgets (small song, 50 ms) and the notes1m budgets avoid contradicting each other? [Consistency, Clarifications]
- [x] CHK008 - Is "no special fast path" consistent with using the shared commit and Undo paths? [Consistency, Spec §FR-005]

## Scenario and Edge Case Coverage

- [x] CHK009 - Are the slow-store/Undo plant and the non-restoring Undo plant both stated with their expected verdict? [Coverage, Spec US2]
- [x] CHK010 - Are unchanged edits, stage errors and stages that did not run covered? [Edge Cases]

## Acceptance Criteria Quality

- [x] CHK011 - Can each success criterion be checked from the bench output alone? [Measurability, SC-001..SC-003]

## Dependencies and Assumptions

- [x] CHK012 - Is the store used (memory) and what it excludes (disk cost, covered elsewhere) documented? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
