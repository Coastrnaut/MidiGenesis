# Wave Plan Review Checklist: RP-235

**Purpose**: Requirements-quality review of the RP-235 spec and wave plan
**Created**: 2026-12-10

Ownership: `[x]` means the reviewer found the requirement well written, not that the work is done. Reviewed by the
feature agent before implement (CLAUDE.md lesson 2026-12-03); each tick names where it is met.

## Requirement Completeness

- [x] CHK001 Does every wave state owner, prerequisite, file count and row count? [Completeness, Spec FR-006, Plan table] Met.
- [x] CHK002 Do the waves account for every live text row of RP-233? [Completeness, Spec SC-002] Met: 17,157 rows, 213 files.
- [x] CHK003 Is the hand-off of live path rows to RP-234 stated? [Completeness, Plan] Met.

## Requirement Clarity

- [x] CHK004 Is the grouping rule for waves stated in terms a reader can apply (RP-189 owner, class, readers)? [Clarity, Spec Clarifications, research.md D1] Met.
- [x] CHK005 Is "byte-identical outputs" tied to named fixtures for Python waves? [Clarity, Spec FR-004, Clarifications] Met.

## Requirement Consistency

- [x] CHK006 Are RP-235's rewording rules the same as RP-195's? [Consistency, Spec FR-001, Terms] Met: by reference.
- [x] CHK007 Is the status after tonight (in progress, ledger pending) consistent with SC-004? [Consistency, Spec Clarifications] Met.

## Acceptance Criteria Quality

- [x] CHK008 Is the end condition measurable by a named check? [Measurability, Spec SC-004] Met: B27, after engineering creates it.

## Scenario and Edge Case Coverage

- [x] CHK009 Are files that move between waves, renamed files and frozen files with live rows covered? [Edge Case, Spec Edge Cases] Met.
- [x] CHK010 Is the owner-notes case (owner's own words) excluded from research edits? [Coverage, Spec Clarifications] Met.

## Dependencies and Assumptions

- [x] CHK011 Are the engineering dependencies (B26, B27, B29) named per wave? [Dependency, Plan table] Met.

## Notes

- 11 of 11 items met; no spec change needed.
