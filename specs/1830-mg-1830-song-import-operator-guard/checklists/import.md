# Import Guard Requirements Quality Checklist: MG-1830

**Purpose**: Unit tests for the requirements of the header-only plan refusal
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Is "header-only plan" defined by a checkable condition (no SECTION)? [Completeness, Spec §Key Entities]
- [x] CHK002 - Are the refusal code, exit code and exact message all specified? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK003 - Is "no folder and no song" on refusal specified, including when the target folder already exists? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK004 - Is the scope of commands guarded stated without doubt? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is the timing (before the folder is touched) stated? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK006 - Are the Edge Cases and FR-004 consistent about plans with sections? [Consistency, Spec §Edge Cases, §FR-004]
- [x] CHK007 - Is the refusal code consistent with the existing plan refusal and its exit code? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK008 - Does the ledger fail text (the guard step skipped) map to a scenario that would catch it? [Traceability, Spec §SC-003]
- [x] CHK009 - Are SC-001..SC-003 countable? [Measurability, Spec §SC]

## Scenario and Edge Coverage

- [x] CHK010 - Is a plan with a real compile error as well as no sections covered (which refusal wins)? [Coverage, Spec §Edge Cases]
- [x] CHK011 - Is a header-only plan given with a journal (`--journal`) covered? [Coverage, Gap]
- [x] CHK012 - Is a plan with sections but no tracks out of scope or covered? [Coverage, Gap]

## Non-Functional and Dependencies

- [x] CHK013 - Are offline, no-spend and unchanged-replay rules stated? [Assumption, Spec §FR-005, §Assumptions]
- [x] CHK014 - Are the shared-file dependencies with MG-1829, MG-1831 and MG-1607 named? [Dependency, Spec §Source]

## Notes

- Review 2026-12-22: 14/14 ticked. Fixes: FR-003 covers an existing target (CHK003); Edge Cases name the error-first order (CHK010),
  the journal case (CHK011) and the out-of-scope plan without tracks (CHK012).
- `/speckit-implement` reads checklist state but does not change markers.
